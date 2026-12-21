#include "render/backend/sdlgpu/frame_recorder.h"

#include "core/math.h"

namespace creact {
    EffectFrame FrameRecorder::effectFrame() const {
        return EffectFrame{
            int(surface_.viewport.w), int(surface_.viewport.h), ratioOrOne(surface_.viewport.w, surface_.logical.w),
            ratioOrOne(surface_.viewport.h, surface_.logical.h), false
        };
    }

    void FrameRecorder::beginLayer(const DrawCmd &cmd) {
        const LayerRect *rect = entryAt(list_.layerRects(), cmd.layer);
        SDL_GPUTexture *target = rect && !rect->empty() ? pipes_.layers.acquire(rect->targetW, rect->targetH) : nullptr;
        layers_.push(target ? SdlSurface{target, *rect} : SdlSurface{}, cmd.clip);
        if (!target) return;

        scissors_.pushBound(effectRegion(cmd.clip, effectFrame()));
        endPass();
        pass_ = beginCurrentPass(SDL_GPU_LOADOP_CLEAR);
        applyScissor();
    }

    void FrameRecorder::endLayer(const DrawCmd &cmd) {
        const auto closed = layers_.pop();
        if (!closed || !closed->target) return;

        scissors_.popBound();
        SDL_GPUTexture *layer = closed->target.texture;
        if (cmd.effect >= 0 && endLayerWithEffect(cmd, closed->target, closed->bounds)) {
            pipes_.layers.giveBack(layer);

            return;
        }

        reopenPass();
        if (pass_) {
            pushClipUniforms(ClipShapeStack::none());
            pipes_.image.submit(pass_, layer, pipes_.imageSampler, cmd.instanceFirst, 1);
            pushClipUniforms(clips_.uniforms());
        }

        pipes_.layers.giveBack(layer);
    }

    bool FrameRecorder::endLayerWithEffect(const DrawCmd &cmd, const SdlSurface &layer, const ClipRect &bounds) {
        const LayerEffect *effect = entryAt(list_.effects(), cmd.effect);
        if (!effect || !pipes_.effectsReady()) return false;

        const EffectFrame frame = effectFrame();
        const EffectTarget src = layer.effectTarget();
        const ScissorRect region = effectRegion(bounds, frame);
        const ScissorRect draw = intersect(region, visibleScissor());
        endPass();
        if (draw.empty()) {
            reopenPass();

            return true;
        }

        if (effect->shadow.present) drawLayerShadow(*effect, layer, region, draw);

        SDL_GPUTexture *blurred = nullptr;
        if (effectBlurs(*effect, frame)) {
            blurred = blurTexture(localFrame(frame, src), layer.texture,
                                  BlurArea{localRegion(region, src), localRegion(draw, src)}, effect->blur);
        }

        const SdlSurface parent = layers_.current();
        SDL_GPUTexture *backdrop = effect->readsBackdrop() ? copyParentBackdrop(parent, src, draw) : nullptr;
        const bool inShader = backdrop != nullptr;
        const BlendMode fixed = effect->fixedBlend() ? effect->blend : BlendMode::Normal;
        compositeEffect(draw,
                        compositeUniforms(frame, *effect, src, parent.effectTarget(), inShader, clips_.uniforms()),
                        blurred ? blurred : layer.texture, backdrop, inShader, fixed);
        pipes_.layers.giveBack(blurred);
        pipes_.layers.giveBack(backdrop);

        return true;
    }

    void FrameRecorder::drawLayerShadow(const LayerEffect &effect, const SdlSurface &layer, const ScissorRect &region,
                                        const ScissorRect &draw) {
        const EffectFrame frame = effectFrame();
        const EffectTarget src = layer.effectTarget();
        SDL_GPUTexture *blurred = nullptr;
        if (shadowBlurs(effect, frame)) {
            const ScissorRect source = shadowSource(draw, region, frame, effect.shadow);
            if (source.empty()) return;

            blurred = blurTexture(localFrame(frame, src), layer.texture,
                                  BlurArea{localRegion(region, src), localRegion(source, src)}, effect.shadow.sigma);
        }

        const BlendMode fixed = effect.fixedBlend() ? effect.blend : BlendMode::Normal;
        const EffectTarget dest = layers_.current().effectTarget();
        compositeEffect(draw, shadowUniforms(frame, effect, src, dest, region, clips_.uniforms()),
                        blurred ? blurred : layer.texture, nullptr, false, fixed);
        endPass();
        pipes_.layers.giveBack(blurred);
    }

    void FrameRecorder::compositeEffect(const ScissorRect &draw, const EffectUniforms &u, SDL_GPUTexture *src,
                                        SDL_GPUTexture *backdrop, bool opaque, BlendMode fixedBlend) {
        pass_ = beginCurrentPass();
        if (!pass_) return;

        setScissor(pass_, localRegion(draw, layers_.current().effectTarget()));
        pipes_.effects.draw(pass_, surface_.cmd, u, src, backdrop, opaque, fixedBlend);
        applyScissor();
        pushClipUniforms(clips_.uniforms());
    }
}
