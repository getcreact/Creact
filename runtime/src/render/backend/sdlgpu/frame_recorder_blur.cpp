#include "render/backend/sdlgpu/frame_recorder.h"

#include <SDL3/SDL.h>

#include <tuple>

namespace creact {
    namespace {
        SDL_GPUBlitRegion blitRegion(SDL_GPUTexture *texture, const ScissorRect &rect) {
            SDL_GPUBlitRegion region{};
            region.texture = texture;
            region.x = Uint32(rect.x);
            region.y = Uint32(rect.y);
            region.w = Uint32(rect.w);
            region.h = Uint32(rect.h);

            return region;
        }
    }

    SDL_GPUTexture *FrameRecorder::blurTexture(const EffectFrame &local, SDL_GPUTexture *source, const BlurArea &area,
                                               float sigma) {
        const int levels = blurDownsampleLevels(local, sigma);
        if (levels == 0) return blurAtFullSize(local, source, area, sigma);

        return blurDownsampled(local, source, area, sigma, levels);
    }

    SDL_GPUTexture *FrameRecorder::blurAtFullSize(const EffectFrame &local, SDL_GPUTexture *source,
                                                  const BlurArea &area, float sigma) {
        SDL_GPUTexture *via = pipes_.layers.acquire(local.width, local.height);
        SDL_GPUTexture *into = via ? pipes_.layers.acquire(local.width, local.height) : nullptr;
        if (into && !blurPasses(local, source, via, into, area, sigma)) {
            pipes_.layers.giveBack(into);
            into = nullptr;
        }

        pipes_.layers.giveBack(via);

        return into;
    }

    SDL_GPUTexture *FrameRecorder::blurDownsampled(const EffectFrame &local, SDL_GPUTexture *source,
                                                   const BlurArea &area, float sigma, int levels) {
        const DownsampledBlur plan = planDownsampledBlur(local, area.region, area.draw, sigma, levels);
        SDL_GPUTexture *out = pipes_.layers.acquire(local.width, local.height);
        SDL_GPUTexture *a = out ? pipes_.layers.acquire(plan.reduced.width, plan.reduced.height) : nullptr;
        SDL_GPUTexture *b = a ? pipes_.layers.acquire(plan.reduced.width, plan.reduced.height) : nullptr;
        if (!b) {
            pipes_.layers.giveBack(out);
            pipes_.layers.giveBack(a);

            return nullptr;
        }

        SDL_GPUTexture *level = downsample(source, plan, a, b, levels);
        SDL_GPUTexture *other = level == a ? b : a;
        const bool blurred = blurPasses(plan.reduced, level, other, level, BlurArea{plan.region, plan.draw}, sigma);
        if (blurred) blit(level, plan.visible, out, upsampledRegion(plan.visible, levels));

        pipes_.layers.giveBack(a);
        pipes_.layers.giveBack(b);
        if (blurred) return out;

        pipes_.layers.giveBack(out);

        return nullptr;
    }

    SDL_GPUTexture *FrameRecorder::downsample(SDL_GPUTexture *source, const DownsampledBlur &plan, SDL_GPUTexture *a,
                                              SDL_GPUTexture *b, int levels) {
        SDL_GPUTexture *from = source;
        ScissorRect fromRect = plan.work;
        for (int step = 1; step <= levels; ++step) {
            SDL_GPUTexture *into = step % 2 == 1 ? a : b;
            const ScissorRect intoRect = downsampledRegion(plan.work, step);
            blit(from, fromRect, into, intoRect);
            from = into;
            fromRect = intoRect;
        }

        return from;
    }

    bool FrameRecorder::blurPasses(const EffectFrame &local, SDL_GPUTexture *source, SDL_GPUTexture *via,
                                   SDL_GPUTexture *into, const BlurArea &area, float sigma) {
        const ScissorRect rows = blurRows(local, area.region, area.draw, sigma);
        SDL_GPUTexture *from = source;
        for (const auto &[to, axis, scissor]:
             {std::tuple{via, BlurAxis::Horizontal, rows}, std::tuple{into, BlurAxis::Vertical, area.draw}}) {
            SDL_GPUColorTargetInfo info{};
            info.texture = to;
            info.load_op = SDL_GPU_LOADOP_LOAD;
            info.store_op = SDL_GPU_STOREOP_STORE;
            SDL_GPURenderPass *pass = SDL_BeginGPURenderPass(surface_.cmd, &info, 1, nullptr);
            if (!pass) return false;

            setFullViewport(pass, Size2{float(local.width), float(local.height)});
            setScissor(pass, scissor);
            pipes_.effects.draw(pass, surface_.cmd, blurPassUniforms(local, area.region, axis, sigma), from, nullptr,
                                true);
            SDL_EndGPURenderPass(pass);
            from = to;
        }

        return true;
    }

    void FrameRecorder::blit(SDL_GPUTexture *from, const ScissorRect &fromRect, SDL_GPUTexture *to,
                             const ScissorRect &toRect) {
        if (fromRect.empty() || toRect.empty()) return;

        SDL_GPUBlitInfo info{};
        info.source = blitRegion(from, fromRect);
        info.destination = blitRegion(to, toRect);
        info.load_op = SDL_GPU_LOADOP_LOAD;
        info.filter = SDL_GPU_FILTER_LINEAR;
        SDL_BlitGPUTexture(surface_.cmd, &info);
    }
}
