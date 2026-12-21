#include "render/backend/sdlgpu/frame_recorder.h"

#include "diagnostics/log.h"

#include <SDL3/SDL.h>

namespace creact {
    namespace {
        SDL_GPUTextureLocation textureAt(SDL_GPUTexture *texture, const ScissorRect &rect) {
            SDL_GPUTextureLocation location{};
            location.texture = texture;
            location.x = Uint32(rect.x);
            location.y = Uint32(rect.y);

            return location;
        }

        void warnSwapchainReadOnce() {
            diag::warnOnce("sdlgpu.effect.swapchain-read",
                           "creact: a backdrop-filter or blend mode needs to read the window's pixels, but no "
                           "offscreen root layer was open; it is drawn without the backdrop");
        }
    }

    bool FrameRecorder::copyRegion(SDL_GPUTexture *src, const ScissorRect &from, SDL_GPUTexture *dst,
                                   const ScissorRect &to) {
        if (from.empty() || from.w != to.w || from.h != to.h) return false;

        SDL_GPUCopyPass *pass = SDL_BeginGPUCopyPass(surface_.cmd);
        if (!pass) return false;

        const SDL_GPUTextureLocation a = textureAt(src, from);
        const SDL_GPUTextureLocation b = textureAt(dst, to);
        SDL_CopyGPUTextureToTexture(pass, &a, &b, Uint32(from.w), Uint32(from.h), 1, false);
        SDL_EndGPUCopyPass(pass);

        return true;
    }

    SDL_GPUTexture *FrameRecorder::clearedTarget(int width, int height) {
        SDL_GPUTexture *target = pipes_.layers.acquire(width, height);
        if (!target) return nullptr;

        SDL_GPUColorTargetInfo info{};
        info.texture = target;
        info.load_op = SDL_GPU_LOADOP_CLEAR;
        info.store_op = SDL_GPU_STOREOP_STORE;
        if (SDL_GPURenderPass *pass = SDL_BeginGPURenderPass(surface_.cmd, &info, 1, nullptr)) {
            SDL_EndGPURenderPass(pass);

            return target;
        }

        pipes_.layers.giveBack(target);

        return nullptr;
    }

    SDL_GPUTexture *FrameRecorder::copyParentBackdrop(const SdlSurface &parent, const EffectTarget &src,
                                                      const ScissorRect &draw) {
        if (parent.texture == root_.texture) {
            warnSwapchainReadOnce();

            return nullptr;
        }

        SDL_GPUTexture *backdrop = pipes_.layers.acquire(src.width, src.height);
        if (!backdrop) return nullptr;

        if (copyRegion(parent.texture, localRegion(draw, parent.effectTarget()), backdrop, localRegion(draw, src))) {
            return backdrop;
        }

        pipes_.layers.giveBack(backdrop);

        return nullptr;
    }

    SDL_GPUTexture *FrameRecorder::copyForBackdrop(const SdlSurface &source, const ScissorRect &needed,
                                                   const EffectTarget &space) {
        SDL_GPUTexture *copy = clearedTarget(space.width, space.height);
        if (!copy) return nullptr;

        const ScissorRect visible = intersect(needed, source.valid());
        if (!visible.empty()) {
            copyRegion(source.texture, localRegion(visible, source.effectTarget()), copy, localRegion(visible, space));
        }

        return copy;
    }

    void FrameRecorder::drawBackdrop(const DrawCmd &cmd) {
        const LayerEffect *effect = entryAt(list_.effects(), cmd.effect);
        if (!effect || !pipes_.effectsReady()) return;

        const SdlSurface source = layers_.below(effect->fromParent ? 1 : 0);
        if (source.texture == root_.texture) {
            warnSwapchainReadOnce();

            return;
        }

        const EffectFrame frame = effectFrame();
        const ScissorRect region = effectRegion(cmd.clip, frame);
        const ScissorRect draw = intersect(region, visibleScissor());
        if (draw.empty()) return;

        endPass();
        const SdlSurface current = layers_.current();
        const bool blurs = effectBlurs(*effect, frame);
        const ScissorRect needed = blurs ? blurReachable(frame, region, draw, effect->blur) : draw;
        const bool inPlace = contains(source.valid(), needed) && (blurs || source.texture != current.texture);
        const EffectTarget space = inPlace ? source.effectTarget() : backdropSpace(region, frame);
        SDL_GPUTexture *copy = inPlace ? nullptr : copyForBackdrop(source, needed, space);
        SDL_GPUTexture *input = inPlace ? source.texture : copy;
        SDL_GPUTexture *blurred = nullptr;
        if (input && blurs) {
            blurred = blurTexture(localFrame(frame, space), input,
                                  BlurArea{localRegion(region, space), localRegion(draw, space)}, effect->blur);
            input = blurred;
        }

        if (input) {
            compositeEffect(draw,
                            compositeUniforms(frame, *effect, space, current.effectTarget(), false, clips_.uniforms()),
                            input, nullptr, false, BlendMode::Normal);
        } else {
            reopenPass();
        }

        pipes_.layers.giveBack(blurred);
        pipes_.layers.giveBack(copy);
    }
}
