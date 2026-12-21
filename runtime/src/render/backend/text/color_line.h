#ifndef CREACT_RENDER_BACKEND_TEXT_COLOR_LINE_H
#define CREACT_RENDER_BACKEND_TEXT_COLOR_LINE_H

#include "render/backend/text/paint_layer.h"

#include <cstdint>
#include <vector>

namespace creact {
    enum class ColorLineExtend : uint8_t {
        Pad = 0,
        Repeat = 1,
        Reflect = 2,
    };

    struct ColorStop {
        float offset = 0.0f;
        LayerPixel color;
    };

    struct ColorLine {
        ColorLineExtend extend = ColorLineExtend::Pad;
        std::vector<ColorStop> stops;

        LayerPixel at(float t) const;

    private:
        float extended(float t) const;

        LayerPixel between(float t) const;
    };
}

#endif
