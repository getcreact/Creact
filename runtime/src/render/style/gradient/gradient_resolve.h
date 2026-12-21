#ifndef CREACT_RENDER_STYLE_GRADIENT_GRADIENT_RESOLVE_H
#define CREACT_RENDER_STYLE_GRADIENT_GRADIENT_RESOLVE_H

#include "render/style/color.h"
#include "render/style/gradient/gradient_spec.h"

#include <cstddef>

namespace creact {
    struct ResolvedGradient {
        GradientMode mode = GradientMode::None;
        bool repeating = false;
        size_t count = 0;
        Color colors[kMaxGradientStops] = {};
        float offsets[kMaxGradientStops] = {};
        float dir[2] = {0.0f, 0.0f};
        float center[2] = {0.0f, 0.0f};
        float invRadius[2] = {1.0f, 1.0f};
        float startAngle = 0.0f;
    };

    ResolvedGradient resolveGradient(const GradientSpec &spec, float w, float h);

    void resampleGradient(ResolvedGradient &g, size_t maxStops);
}

#endif
