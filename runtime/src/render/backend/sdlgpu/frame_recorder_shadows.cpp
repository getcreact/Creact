#include "render/backend/sdlgpu/frame_recorder.h"

#include "diagnostics/log.h"
#include "render/backend/draw/instance_bounds.h"

#include <SDL3/SDL.h>

#include <algorithm>

namespace creact {
    namespace {
        template<typename Instance>
        bool unionOfInstances(std::span<const DrawCmd> cmds, size_t first, size_t end,
                              const std::vector<Instance> &instances, BlurBox &box) {
            bool any = false;
            for (size_t c = first; c < end; ++c) {
                const size_t last = std::min(cmds[c].instanceFirst + cmds[c].instanceCount, instances.size());
                for (size_t i = cmds[c].instanceFirst; i < last; ++i) {
                    const Instance &inst = instances[i];
                    const AffineBounds b = transformedBounds(instanceTransform(inst), inst.x, inst.y, inst.w, inst.h);
                    growToInclude(box, any, b.x0, b.y0, b.x1 - b.x0, b.y1 - b.y0);
                }
            }

            return any;
        }

        bool sameBatch(const DrawCmd &a, const DrawCmd &b) {
            return a.kind == b.kind && a.shadowBlur == b.shadowBlur && a.texture == b.texture;
        }
    }

    Size2 FrameRecorder::targetSize() const {
        return Size2{float(pipes_.blur.rtWidth()), float(pipes_.blur.rtHeight())};
    }

    SDL_GPURenderPass *FrameRecorder::beginTargetPass(SDL_GPUTexture *target, Size2 size, const ScissorRect &scissor) {
        SDL_GPUColorTargetInfo info{};
        info.texture = target;
        info.load_op = SDL_GPU_LOADOP_CLEAR;
        info.store_op = SDL_GPU_STOREOP_STORE;
        SDL_GPURenderPass *pass = SDL_BeginGPURenderPass(surface_.cmd, &info, 1, nullptr);
        if (!pass) return nullptr;

        setFullViewport(pass, size);
        setScissor(pass, scissor);
        const Globals globals{{surface_.logical.w, surface_.logical.h}, {0.0f, 0.0f}};
        SDL_PushGPUVertexUniformData(surface_.cmd, 0, &globals, sizeof(globals));
        pushClipUniforms(ClipShapeStack::none());

        return pass;
    }

    FrameRecorder::ShadowBatch FrameRecorder::shadowBatchAt(size_t index) const {
        const std::span<const DrawCmd> cmds = list_.commands();
        size_t end = index + 1;
        while (end < cmds.size() && sameBatch(cmds[index], cmds[end])) ++end;

        return ShadowBatch{
            cmds[index].kind, index, end, cmds[index].shadowBlur * dpiScale_,
            static_cast<SDL_GPUTexture *>(cmds[index].texture)
        };
    }

    size_t FrameRecorder::drawShadowBatch(size_t index) {
        const ShadowBatch batch = shadowBatchAt(index);
        if (!blurReady_) {
            reopenPass();

            return batch.end;
        }

        BlurBox box;
        if (!batch.hasSilhouettes() || !shadowBounds(batch, box)) return batch.end;

        const ScissorRect seed = renderTargetScissor(box, targetSize());
        if (seed.empty()) return batch.end;

        endPass();
        SDL_GPUTexture *blurred = renderShadowSilhouettes(batch, seed) ? blurSilhouettes(batch.blurPx, box) : nullptr;
        if (blurred) compositeShadow(blurred, box);
        else reopenPass();

        return batch.end;
    }

    bool FrameRecorder::shadowBounds(const ShadowBatch &batch, BlurBox &box) const {
        const std::span<const DrawCmd> cmds = list_.commands();
        const bool any = batch.kind == DrawKind::TextShadow
                             ? unionOfInstances(cmds, batch.first, batch.end, list_.texts(), box)
                             : unionOfInstances(cmds, batch.first, batch.end, list_.images(), box);
        if (!any) return false;

        box = toRenderTarget(box, surface_.logical, targetSize());

        return true;
    }

    bool FrameRecorder::renderShadowSilhouettes(const ShadowBatch &batch, const ScissorRect &scissor) {
        if (!pipes_.blur.rtA()) return false;

        SDL_GPURenderPass *pass = beginTargetPass(pipes_.blur.rtA(), targetSize(), scissor);
        if (!pass) {
            CREACT_LOG_ERROR("Renderer: shadow RT pass: %s", SDL_GetError());

            return false;
        }

        const bool text = batch.kind == DrawKind::TextShadow;
        const std::span<const DrawCmd> cmds = list_.commands();
        for (size_t c = batch.first; c < batch.end; ++c) {
            if (text) {
                pipes_.textShadow.submit(pass, glyphs_.samplerBindings(), cmds[c].instanceFirst, cmds[c].instanceCount);
            } else {
                pipes_.imageShadow.submit(pass, batch.texture, pipes_.imageSampler, cmds[c].instanceFirst,
                                          cmds[c].instanceCount);
            }
        }

        SDL_EndGPURenderPass(pass);

        return true;
    }

    SDL_GPUTexture *FrameRecorder::blurSilhouettes(float blurPx, BlurBox &box) {
        SDL_GPUTexture *targets[2] = {pipes_.blur.rtA(), pipes_.blur.rtB()};
        const Size2 size = targetSize();
        if (!targets[0] || !targets[1] || size.w <= 0.0f || size.h <= 0.0f) return nullptr;

        const BlurSchedule schedule = blurSchedule(blurPx);
        int src = 0;
        for (int iteration = 0; iteration < schedule.iterations * 2; ++iteration) {
            const bool horizontal = iteration % 2 == 0;
            if (horizontal) {
                box.x0 -= schedule.reach;
                box.x1 += schedule.reach;
            } else {
                box.y0 -= schedule.reach;
                box.y1 += schedule.reach;
            }

            SDL_GPURenderPass *pass = beginTargetPass(targets[1 - src], size, renderTargetScissor(box, size));
            if (!pass) return nullptr;

            pipes_.blur.drawBlur(pass, surface_.cmd, targets[src], horizontal ? 1.0f : 0.0f, horizontal ? 0.0f : 1.0f,
                                 schedule.stepPx);
            SDL_EndGPURenderPass(pass);
            src = 1 - src;
        }

        return targets[src];
    }

    void FrameRecorder::compositeShadow(SDL_GPUTexture *blurred, const BlurBox &box) {
        pass_ = beginCurrentPass();
        if (!pass_) return;

        const ScissorRect blit = blitScissor(box, targetSize(), surface_.viewport, visibleScissor());
        if (!blit.empty()) {
            const SdlSurface current = layers_.current();
            const EffectTarget space = current.effectTarget();
            const float uvRect[4] = {
                float(space.x) / surface_.viewport.w, float(space.y) / surface_.viewport.h,
                float(space.width) / surface_.viewport.w, float(space.height) / surface_.viewport.h
            };
            setScissor(pass_, localRegion(blit, space));
            pipes_.blur.drawBlit(pass_, surface_.cmd, blurred, uvRect);
            pushGlobals(current);
        }

        applyScissor();
    }
}
