#ifndef CREACT_RENDER_STYLE_GRADIENT_GRADIENT_SPEC_H
#define CREACT_RENDER_STYLE_GRADIENT_GRADIENT_SPEC_H

#include "render/style/color.h"
#include "render/style/length_percentage.h"

#include <cstddef>
#include <cstdint>

namespace creact {
    constexpr size_t kMaxGradientStops = 32;

    enum class GradientMode : uint8_t {
        None = 0,
        Linear = 1,
        Radial = 2,
        Conic = 3,
    };

    enum class RadialSize : uint8_t { FarthestCorner = 0, FarthestSide, ClosestCorner, ClosestSide, Explicit };

    struct GradientSpec {
        GradientMode mode = GradientMode::None;
        bool repeating = false;
        uint8_t stopCount = 0;
        Color stops[kMaxGradientStops] = {};
        float offsets[kMaxGradientStops] = {};
        float offsetPx[kMaxGradientStops] = {};
        bool hasOffset[kMaxGradientStops] = {};
        float directionX = 0.0f;
        float directionY = 1.0f;
        float angleDeg = 180.0f;
        int8_t cornerX = 0;
        int8_t cornerY = 0;
        LengthPercentage centerX{50.0f, 0.0f};
        LengthPercentage centerY{50.0f, 0.0f};
        bool circle = false;
        RadialSize size = RadialSize::FarthestCorner;
        LengthPercentage sizeX, sizeY;

        bool valid() const { return mode != GradientMode::None && stopCount >= 2; }
    };
}

#endif
