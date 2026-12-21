#include "render/backend/effect_geometry.h"

#include "render/backend/draw/layer_rect.h"

#include <algorithm>
#include <cmath>

namespace creact {
    namespace {
        constexpr float kMinBlurDevicePx = 0.25f;
        constexpr float kBlurReachSigmas = 3.0f;
        constexpr float kSharpBlurSigma = float(kEffectBlurTapBudget) / kBlurReachSigmas;
        constexpr int kMaxBlurDownsampleLevels = 6;

        bool finite(const ClipRect &rect) {
            return std::isfinite(rect.x) && std::isfinite(rect.y) && std::isfinite(rect.w) && std::isfinite(rect.h);
        }

        int clampedPixel(float device, int low, int high) {
            return int(std::clamp(device, float(low), float(high)));
        }

        bool blursOnDevice(float sigma, const EffectFrame &frame) {
            return sigma * std::max(frame.scaleX, frame.scaleY) >= kMinBlurDevicePx;
        }

        ScissorRect grown(const ScissorRect &r, int dx, int dy) {
            return ScissorRect{r.x - dx, r.y - dy, r.w + 2 * dx, r.h + 2 * dy};
        }

        ScissorRect frameRect(const EffectFrame &frame) {
            return ScissorRect{0, 0, frame.width, frame.height};
        }

        int shrinkOutward(int end, int levels) {
            return (end + (1 << levels) - 1) >> levels;
        }

        int kernelReachPx(float deviceSigma) {
            const BlurKernel kernel = blurKernel(deviceSigma);

            return int(std::ceil(kernel.step * float(kernel.taps))) + 1;
        }
    }

    BlurKernel blurKernel(float deviceSigma) {
        const float sigma = std::max(deviceSigma, 1e-3f);
        const float reach = kBlurReachSigmas * sigma;
        const float step = std::max(1.0f, reach / float(kEffectBlurTapBudget));
        const int taps = std::clamp(int(std::ceil(reach / step)), 1, kEffectBlurTapBudget);

        return BlurKernel{step, taps, sigma / step};
    }

    ScissorRect effectRegion(const ClipRect &logical, const EffectFrame &frame) {
        if (!finite(logical)) return ScissorRect{};

        const int x0 = clampedPixel(std::floor(logical.x * frame.scaleX), 0, frame.width);
        const int y0 = clampedPixel(std::floor(logical.y * frame.scaleY), 0, frame.height);
        const int x1 = clampedPixel(std::ceil((logical.x + logical.w) * frame.scaleX), x0, frame.width);
        const int y1 = clampedPixel(std::ceil((logical.y + logical.h) * frame.scaleY), y0, frame.height);

        return ScissorRect{x0, y0, x1 - x0, y1 - y0};
    }

    ScissorRect localRegion(const ScissorRect &device, const EffectTarget &space) {
        return ScissorRect{device.x - space.x, device.y - space.y, device.w, device.h};
    }

    EffectFrame localFrame(const EffectFrame &frame, const EffectTarget &space) {
        return EffectFrame{space.width, space.height, frame.scaleX, frame.scaleY, frame.bottomUp};
    }

    EffectTarget backdropSpace(const ScissorRect &region, const EffectFrame &frame) {
        return EffectTarget{
            region.x, region.y, layerTargetExtent(region.w, frame.width), layerTargetExtent(region.h, frame.height)
        };
    }

    bool effectBlurs(const LayerEffect &effect, const EffectFrame &frame) {
        return blursOnDevice(effect.blur, frame);
    }

    bool shadowBlurs(const LayerEffect &effect, const EffectFrame &frame) {
        return effect.shadow.present && blursOnDevice(effect.shadow.sigma, frame);
    }

    ScissorRect shadowSource(const ScissorRect &draw, const ScissorRect &region, const EffectFrame &frame,
                             const LayerShadow &shadow) {
        const float dx = shadow.dx * frame.scaleX;
        const float dy = shadow.dy * frame.scaleY;
        const int x0 = int(std::floor(float(draw.x) - dx)) - 1;
        const int y0 = int(std::floor(float(draw.y) - dy)) - 1;
        const int x1 = int(std::ceil(float(draw.x + draw.w) - dx)) + 1;
        const int y1 = int(std::ceil(float(draw.y + draw.h) - dy)) + 1;

        return intersect(ScissorRect{x0, y0, x1 - x0, y1 - y0}, region);
    }

    int blurDownsampleLevels(const EffectFrame &frame, float sigma) {
        float deviceSigma = sigma * std::max(frame.scaleX, frame.scaleY);
        int levels = 0;
        while (deviceSigma > kSharpBlurSigma && levels < kMaxBlurDownsampleLevels) {
            deviceSigma *= 0.5f;
            ++levels;
        }

        return levels;
    }

    BlurReach blurReach(const EffectFrame &frame, float sigma) {
        return BlurReach{kernelReachPx(sigma * frame.scaleX), kernelReachPx(sigma * frame.scaleY)};
    }

    ScissorRect downsampledRegion(const ScissorRect &region, int levels) {
        const int x0 = region.x >> levels;
        const int y0 = region.y >> levels;
        const int x1 = shrinkOutward(region.x + region.w, levels);
        const int y1 = shrinkOutward(region.y + region.h, levels);

        return ScissorRect{x0, y0, x1 - x0, y1 - y0};
    }

    EffectFrame downsampledFrame(const EffectFrame &frame, int levels) {
        const float factor = float(1 << levels);

        return EffectFrame{
            (frame.width + 1) / 2, (frame.height + 1) / 2, frame.scaleX / factor, frame.scaleY / factor, frame.bottomUp
        };
    }

    ScissorRect upsampledRegion(const ScissorRect &region, int levels) {
        return ScissorRect{region.x << levels, region.y << levels, region.w << levels, region.h << levels};
    }

    ScissorRect blurReachable(const EffectFrame &frame, const ScissorRect &region, const ScissorRect &draw,
                              float sigma) {
        const BlurReach reach = blurReach(frame, sigma);

        return intersect(region, grown(draw, reach.x, reach.y));
    }

    ScissorRect blurRows(const EffectFrame &frame, const ScissorRect &region, const ScissorRect &draw, float sigma) {
        return intersect(grown(draw, 0, blurReach(frame, sigma).y), region);
    }

    DownsampledBlur planDownsampledBlur(const EffectFrame &frame, const ScissorRect &region, const ScissorRect &draw,
                                        float sigma, int levels) {
        DownsampledBlur plan;
        plan.reduced = downsampledFrame(frame, levels);
        const ScissorRect reachable = blurReachable(frame, region, draw, sigma);
        plan.work = intersect(upsampledRegion(downsampledRegion(reachable, levels), levels), frameRect(frame));
        plan.visible = downsampledRegion(draw, levels);
        plan.region = downsampledRegion(intersect(region, plan.work), levels);
        plan.draw = intersect(grown(plan.visible, 1, 1), frameRect(plan.reduced));

        return plan;
    }
}
