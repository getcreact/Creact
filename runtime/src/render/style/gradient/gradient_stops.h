#ifndef CREACT_RENDER_STYLE_GRADIENT_GRADIENT_STOPS_H
#define CREACT_RENDER_STYLE_GRADIENT_GRADIENT_STOPS_H

#include "render/style/color.h"

#include <span>
#include <string_view>
#include <vector>

namespace creact {
    struct GradientStop {
        Color color;
        float offset = 0.0f;
        float offsetPx = 0.0f;
        bool hasOffset = false;
    };

    bool parseGradientStops(std::string_view chunk, bool angular, std::vector<GradientStop> &out);

    void resolveStopOffsets(std::span<GradientStop> stops);

    void resampleStops(std::span<const GradientStop> stops, std::span<GradientStop> out);
}

#endif
