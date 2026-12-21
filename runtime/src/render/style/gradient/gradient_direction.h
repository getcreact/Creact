#ifndef CREACT_RENDER_STYLE_GRADIENT_GRADIENT_DIRECTION_H
#define CREACT_RENDER_STYLE_GRADIENT_GRADIENT_DIRECTION_H

#include <cstdint>
#include <optional>
#include <string_view>

namespace creact {
    struct LinearDirection {
        float deg = 180.0f;
        int8_t cornerX = 0;
        int8_t cornerY = 0;
    };

    std::optional<LinearDirection> parseLinearDirection(std::string_view spec);
}

#endif
