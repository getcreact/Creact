#ifndef CREACT_RENDER_BACKEND_SHADOW_GEOMETRY_H
#define CREACT_RENDER_BACKEND_SHADOW_GEOMETRY_H

#include "render/backend/scissor_stack.h"

namespace creact {
    constexpr int kBlurKernelHalfTaps = 8;
    constexpr int kShadowBlurDownsample = 2;

    struct BlurBox {
        float x0 = 0, y0 = 0, x1 = 0, y1 = 0;
    };

    struct BlurSchedule {
        int iterations = 1;
        float stepPx = 1.0f;
        float reach = 0.0f;
    };

    struct Size2 {
        float w = 0.0f;
        float h = 0.0f;
    };

    void growToInclude(BlurBox &box, bool &any, float x, float y, float w, float h);

    BlurBox toRenderTarget(const BlurBox &logical, Size2 logicalSize, Size2 targetSize);

    ScissorRect renderTargetScissor(const BlurBox &box, Size2 targetSize);

    ScissorRect blitScissor(const BlurBox &box, Size2 targetSize, Size2 viewport, const ScissorRect &clip);

    BlurSchedule blurSchedule(float blurPx);

    int shadowTargetExtent(int framebufferExtent);
}

#endif
