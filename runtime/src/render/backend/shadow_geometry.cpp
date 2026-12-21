#include "render/backend/shadow_geometry.h"

#include "core/math.h"

#include <algorithm>
#include <cmath>

namespace creact {
    namespace {
        constexpr float kTargetPad = 2.0f;
        constexpr int kBlitLeadPad = 3;
        constexpr int kBlitTrailPad = 4;
        constexpr float kWideBlurPx = 16.0f;
        constexpr float kSteppedBlurPx = 8.0f;
        constexpr float kMaxStepPx = 4.0f;
        constexpr float kKernelSlack = 2.0f;

        int blitPixel(float v, float extent) {
            return v > 0.0f ? int(std::min(v, extent + float(kBlitTrailPad))) : 0;
        }
    }

    void growToInclude(BlurBox &box, bool &any, float x, float y, float w, float h) {
        if (w <= 0.0f || h <= 0.0f) return;

        if (!any) {
            box = BlurBox{x, y, x + w, y + h};
            any = true;

            return;
        }

        box = BlurBox{std::min(box.x0, x), std::min(box.y0, y), std::max(box.x1, x + w), std::max(box.y1, y + h)};
    }

    BlurBox toRenderTarget(const BlurBox &logical, Size2 logicalSize, Size2 targetSize) {
        const float sx = ratioOrOne(targetSize.w, logicalSize.w);
        const float sy = ratioOrOne(targetSize.h, logicalSize.h);

        return BlurBox{
            logical.x0 * sx - kTargetPad, logical.y0 * sy - kTargetPad, logical.x1 * sx + kTargetPad,
            logical.y1 * sy + kTargetPad
        };
    }

    ScissorRect renderTargetScissor(const BlurBox &box, Size2 targetSize) {
        const float x0 = std::clamp(box.x0, 0.0f, targetSize.w);
        const float y0 = std::clamp(box.y0, 0.0f, targetSize.h);
        const float x1 = std::clamp(box.x1, x0, targetSize.w);
        const float y1 = std::clamp(box.y1, y0, targetSize.h);
        const int left = int(x0);
        const int top = int(y0);

        return ScissorRect{left, top, int(std::ceil(x1)) - left, int(std::ceil(y1)) - top};
    }

    ScissorRect blitScissor(const BlurBox &box, Size2 targetSize, Size2 viewport, const ScissorRect &clip) {
        const float ux = ratioOrOne(viewport.w, targetSize.w);
        const float uy = ratioOrOne(viewport.h, targetSize.h);
        const int vw = int(viewport.w);
        const int vh = int(viewport.h);
        int x0 = blitPixel(box.x0 * ux, viewport.w) - kBlitLeadPad;
        int y0 = blitPixel(box.y0 * uy, viewport.h) - kBlitLeadPad;
        int x1 = blitPixel(box.x1 * ux, viewport.w) + kBlitTrailPad;
        int y1 = blitPixel(box.y1 * uy, viewport.h) + kBlitTrailPad;
        x0 = std::clamp(std::max(x0, clip.x), 0, vw);
        y0 = std::clamp(std::max(y0, clip.y), 0, vh);
        x1 = std::clamp(std::min(x1, clip.x + clip.w), x0, vw);
        y1 = std::clamp(std::min(y1, clip.y + clip.h), y0, vh);

        return ScissorRect{x0, y0, x1 - x0, y1 - y0};
    }

    BlurSchedule blurSchedule(float blurPx) {
        BlurSchedule s;
        s.iterations = blurPx > kWideBlurPx ? 2 : 1;
        if (blurPx > kSteppedBlurPx) s.stepPx = std::clamp(blurPx / kWideBlurPx, 1.0f, kMaxStepPx);

        s.stepPx /= float(kShadowBlurDownsample);
        s.reach = float(kBlurKernelHalfTaps) * s.stepPx + kKernelSlack;

        return s;
    }

    int shadowTargetExtent(int framebufferExtent) {
        return std::max(1, (framebufferExtent + kShadowBlurDownsample - 1) / kShadowBlurDownsample);
    }
}
