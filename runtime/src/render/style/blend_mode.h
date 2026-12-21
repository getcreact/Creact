#ifndef CREACT_RENDER_STYLE_BLEND_MODE_H
#define CREACT_RENDER_STYLE_BLEND_MODE_H

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string_view>

namespace creact {
    enum class BlendMode : uint8_t {
        Normal,
        Screen,
        Multiply,
        PlusLighter,
        Overlay,
        Darken,
        Lighten,
        ColorDodge,
        ColorBurn,
        HardLight,
        SoftLight,
        Difference,
        Exclusion,
        Hue,
        Saturation,
        Color,
        Luminosity,
    };

    constexpr size_t kFixedFunctionBlendModeCount = 4;

    constexpr size_t kAllBlendModeCount = 17;

    constexpr bool fixedFunctionBlend(BlendMode mode) {
        return static_cast<size_t>(mode) < kFixedFunctionBlendModeCount;
    }

    constexpr bool fixedFunctionBlendOver(BlendMode mode, bool transparentBackdrop) {
        return fixedFunctionBlend(mode) && !(transparentBackdrop && mode == BlendMode::Multiply);
    }

    enum class BlendFactor : uint8_t {
        One,
        OneMinusSrcAlpha,
        OneMinusSrcColor,
        DstColor,
    };

    struct BlendEquation {
        BlendFactor srcColor = BlendFactor::One;
        BlendFactor dstColor = BlendFactor::OneMinusSrcAlpha;
        BlendFactor srcAlpha = BlendFactor::One;
        BlendFactor dstAlpha = BlendFactor::OneMinusSrcAlpha;
    };

    std::optional<BlendMode> parseBlendMode(std::string_view value);

    BlendEquation blendEquation(BlendMode mode);

    inline size_t blendModeIndex(BlendMode mode) {
        return fixedFunctionBlend(mode) ? static_cast<size_t>(mode) : 0;
    }

    const char *blendModeName(BlendMode mode);
}

#endif
