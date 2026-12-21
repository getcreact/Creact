#include "render/backend/sdlgpu/frame_recorder.h"

#include "core/math.h"
#include "diagnostics/log.h"
#include "render/backend/draw/layer_rect.h"

#include <SDL3/SDL.h>

#include <algorithm>

namespace creact {
    namespace {
        LayerRect rootRect(const FrameSurface &surface) {
            return fullLayerRect(LayerSpace{1.0f, 1.0f, int(surface.viewport.w), int(surface.viewport.h)});
        }
    }

    FrameRecorder::FrameRecorder(SurfacePipelines &pipes, SdlGpuGlyphAtlas &glyphs, const DrawList &list,
                                 const FrameSurface &surface)
        : pipes_(pipes),
          glyphs_(glyphs),
          list_(list),
          surface_(surface),
          root_{surface.target, rootRect(surface)},
          scissors_(
              int(surface.viewport.w), int(surface.viewport.h),
              ScissorScale{
                  ratioOrOne(surface.viewport.w, surface.logical.w), ratioOrOne(surface.viewport.h, surface.logical.h)
              }),
          clips_(list.clipShapes()),
          layers_(root_),
          dpiScale_(ratioOrOne(surface.viewport.w, surface.logical.w)) {
    }

    bool FrameRecorder::record() {
        const bool recorded = recordCommands();
        pipes_.layers.endFrame();

        return recorded;
    }

    bool FrameRecorder::recordCommands() {
        if (list_.commands().empty()) return true;

        prepareShadows();
        uploadInstances();
        glyphs_.flushUploads(surface_.cmd);
        const GradientUniforms noGradient{};
        SDL_PushGPUFragmentUniformData(surface_.cmd, 1, &noGradient, sizeof(noGradient));
        pass_ = beginCurrentPass();
        const std::span<const DrawCmd> cmds = list_.commands();
        for (size_t i = 0; i < cmds.size() && pass_;) i = drawCommand(i);
        if (!pass_) return false;

        endPass();

        return true;
    }

    void FrameRecorder::prepareShadows() {
        for (const DrawCmd &cmd: list_.commands()) {
            textShadows_ = textShadows_ || cmd.kind == DrawKind::TextShadow;
            imageShadows_ = imageShadows_ || cmd.kind == DrawKind::ImageShadow;
        }

        if (!(textShadows_ || imageShadows_) || !pipes_.ensureShadowsReady(textShadows_, imageShadows_)) return;

        blurReady_ = pipes_.blur.ensureRenderTargets(int(surface_.viewport.w), int(surface_.viewport.h));
    }

    void FrameRecorder::uploadInstances() {
        SDL_GPUCommandBuffer *cmd = surface_.cmd;
        const auto &boxes = list_.boxes();
        const auto &texts = list_.texts();
        const auto &images = list_.images();
        if (!boxes.empty()) pipes_.box.uploadInstances(cmd, boxes.data(), boxes.size());

        if (!texts.empty()) pipes_.text.uploadInstances(cmd, texts.data(), texts.size());

        if (!images.empty()) pipes_.image.uploadInstances(cmd, images.data(), images.size());

        if (!blurReady_) return;

        if (textShadows_ && !texts.empty()) pipes_.textShadow.uploadInstances(cmd, texts.data(), texts.size());

        if (imageShadows_ && !images.empty()) pipes_.imageShadow.uploadInstances(cmd, images.data(), images.size());
    }

    void FrameRecorder::pushClipUniforms(const ClipUniforms &uniforms) {
        SDL_PushGPUFragmentUniformData(surface_.cmd, 0, &uniforms, sizeof(uniforms));
    }

    void FrameRecorder::pushGlobals(const SdlSurface &surface) {
        const float sx = ratioOrOne(surface_.viewport.w, surface_.logical.w);
        const float sy = ratioOrOne(surface_.viewport.h, surface_.logical.h);
        const Globals globals{
            {float(surface.rect.targetW) / sx, float(surface.rect.targetH) / sy},
            {float(surface.rect.x) / sx, float(surface.rect.y) / sy}
        };
        SDL_PushGPUVertexUniformData(surface_.cmd, 0, &globals, sizeof(globals));
    }

    SDL_GPURenderPass *FrameRecorder::openPass(const SdlSurface &surface, SDL_GPULoadOp load) {
        SDL_GPUColorTargetInfo info{};
        info.texture = surface.texture;
        info.load_op = load;
        info.store_op = SDL_GPU_STOREOP_STORE;
        SDL_GPURenderPass *pass = SDL_BeginGPURenderPass(surface_.cmd, &info, 1, nullptr);
        if (!pass) {
            CREACT_LOG_ERROR("SDL_BeginGPURenderPass: %s", SDL_GetError());

            return nullptr;
        }

        setFullViewport(pass, Size2{float(surface.rect.targetW), float(surface.rect.targetH)});
        pushGlobals(surface);

        return pass;
    }

    SDL_GPURenderPass *FrameRecorder::beginCurrentPass(SDL_GPULoadOp load) {
        SDL_GPURenderPass *pass = openPass(layers_.current(), load);
        if (!pass) return nullptr;

        pushClipUniforms(clips_.uniforms());

        return pass;
    }

    void FrameRecorder::reopenPass() {
        endPass();
        pass_ = beginCurrentPass();
        applyScissor();
    }

    void FrameRecorder::setScissor(SDL_GPURenderPass *pass, const ScissorRect &local) {
        if (!pass) return;

        const SDL_Rect rect = toSdlRect(ScissorRect{local.x, local.y, std::max(local.w, 0), std::max(local.h, 0)});
        SDL_SetGPUScissor(pass, &rect);
    }

    ScissorRect FrameRecorder::visibleScissor() const {
        return intersect(scissors_.top(), layers_.current().valid());
    }

    void FrameRecorder::applyScissor() {
        setScissor(pass_, localRegion(visibleScissor(), layers_.current().effectTarget()));
    }

    void FrameRecorder::applyClip() {
        if (clips_.takeChanged()) pushClipUniforms(clips_.uniforms());
    }

    void FrameRecorder::endPass() {
        if (pass_) SDL_EndGPURenderPass(pass_);

        pass_ = nullptr;
    }

    size_t FrameRecorder::drawCommand(size_t index) {
        const DrawCmd &cmd = list_.commands()[index];
        switch (cmd.kind) {
            case DrawKind::Box: drawBoxes(cmd); break;
            case DrawKind::Text: drawText(cmd); break;
            case DrawKind::Image: drawImage(cmd); break;
            case DrawKind::TextShadow:
            case DrawKind::ImageShadow: return drawShadowBatch(index);
            case DrawKind::BeginClip:
                scissors_.push(cmd.clip);
                clips_.push(cmd.shape);
                applyScissor();
                applyClip();
                break;
            case DrawKind::EndClip:
                scissors_.pop();
                clips_.pop();
                applyScissor();
                applyClip();
                break;
            case DrawKind::BeginLayer: beginLayer(cmd); break;
            case DrawKind::EndLayer: endLayer(cmd); break;
            case DrawKind::Backdrop: drawBackdrop(cmd); break;
        }

        return index + 1;
    }

    void FrameRecorder::drawBoxes(const DrawCmd &cmd) {
        if (const GradientUniforms *gradient = entryAt(list_.gradients(), cmd.gradient)) {
            SDL_PushGPUFragmentUniformData(surface_.cmd, 1, gradient, sizeof(*gradient));
        }

        pipes_.box.submit(pass_, cmd.instanceFirst, cmd.instanceCount);
    }

    void FrameRecorder::drawText(const DrawCmd &cmd) {
        pipes_.text.submit(pass_, glyphs_.samplerBindings(), cmd.instanceFirst, cmd.instanceCount);
    }

    void FrameRecorder::drawImage(const DrawCmd &cmd) {
        pipes_.image.submit(pass_, static_cast<SDL_GPUTexture *>(cmd.texture), pipes_.imageSampler, cmd.instanceFirst,
                            cmd.instanceCount, cmd.blend);
    }
}
