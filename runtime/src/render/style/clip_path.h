#ifndef CREACT_RENDER_STYLE_CLIP_PATH_H
#define CREACT_RENDER_STYLE_CLIP_PATH_H

#include "render/style/length_percentage.h"

#include <cstdint>
#include <optional>
#include <string_view>
#include <vector>

namespace creact {
    enum class ClipPathKind : uint8_t { None = 0, Inset, Circle, Ellipse, Polygon };

    enum class ShapeRadiusKind : uint8_t { Length = 0, ClosestSide, FarthestSide };

    struct ShapeRadius {
        ShapeRadiusKind kind = ShapeRadiusKind::Length;
        LengthPercentage value;
    };

    struct ClipPathSpec {
        ClipPathKind kind = ClipPathKind::None;
        LengthPercentage inset[4];
        LengthPercentage round[4];
        ShapeRadius rx, ry;
        LengthPercentage cx{50.0f, 0.0f}, cy{50.0f, 0.0f};
        bool evenOdd = false;
        std::vector<LengthPercentage> points;
    };

    std::optional<ClipPathSpec> parseClipPath(std::string_view value);
}

#endif
