#ifndef CREACT_LAYOUT_PAINT_PAINT_OUTLINE_VALUES_H
#define CREACT_LAYOUT_PAINT_PAINT_OUTLINE_VALUES_H

#include "render/primitive_node.h"

#include <optional>
#include <string_view>

namespace creact {
    constexpr float kMediumOutlineWidth = 3.0f;

    struct OutlineStyle {
        OutlineMode code = OutlineMode::None;
        BorderStyle full = BorderStyle::None;
    };

    struct OutlineParts {
        OutlineStyle style;
        float width = kMediumOutlineWidth;
        bool colorSeen = false;
        std::optional<Color> color;
    };

    std::optional<OutlineStyle> outlineStyleOf(std::string_view s);

    std::optional<float> outlineLengthOf(const PropValue &v);

    std::optional<OutlineParts> outlineOf(const PropValue &v);
}

#endif
