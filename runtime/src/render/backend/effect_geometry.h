#ifndef CREACT_RENDER_BACKEND_EFFECT_GEOMETRY_H
#define CREACT_RENDER_BACKEND_EFFECT_GEOMETRY_H

#include "render/backend/draw/draw_types.h"
#include "render/backend/scissor_stack.h"

namespace creact {
    struct EffectFrame {
        int width = 0;
        int height = 0;
        float scaleX = 1.0f;
        float scaleY = 1.0f;
        bool bottomUp = false;
    };

    struct EffectTarget {
        int x = 0;
        int y = 0;
        int width = 0;
        int height = 0;
    };

    struct BlurKernel {
        float step = 1.0f;
        int taps = 1;
        float sigmaInSteps = 1.0f;
    };

    struct BlurReach {
        int x = 0;
        int y = 0;
    };

    struct DownsampledBlur {
        ScissorRect work;
        ScissorRect visible;
        ScissorRect region;
        ScissorRect draw;
        EffectFrame reduced;
    };

    constexpr int kEffectBlurTapBudget = 32;

    BlurKernel blurKernel(float deviceSigma);

    ScissorRect effectRegion(const ClipRect &logical, const EffectFrame &frame);

    ScissorRect localRegion(const ScissorRect &device, const EffectTarget &space);

    EffectFrame localFrame(const EffectFrame &frame, const EffectTarget &space);

    EffectTarget backdropSpace(const ScissorRect &region, const EffectFrame &frame);

    bool effectBlurs(const LayerEffect &effect, const EffectFrame &frame);

    bool shadowBlurs(const LayerEffect &effect, const EffectFrame &frame);

    ScissorRect shadowSource(const ScissorRect &draw, const ScissorRect &region, const EffectFrame &frame,
                             const LayerShadow &shadow);

    int blurDownsampleLevels(const EffectFrame &frame, float sigma);

    BlurReach blurReach(const EffectFrame &frame, float sigma);

    ScissorRect downsampledRegion(const ScissorRect &region, int levels);

    EffectFrame downsampledFrame(const EffectFrame &frame, int levels);

    ScissorRect upsampledRegion(const ScissorRect &region, int levels);

    ScissorRect blurReachable(const EffectFrame &frame, const ScissorRect &region, const ScissorRect &draw,
                              float sigma);

    ScissorRect blurRows(const EffectFrame &frame, const ScissorRect &region, const ScissorRect &draw, float sigma);

    DownsampledBlur planDownsampledBlur(const EffectFrame &frame, const ScissorRect &region, const ScissorRect &draw,
                                        float sigma, int levels);
}

#endif
