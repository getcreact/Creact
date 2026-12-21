#ifndef CREACT_RENDER_STYLE_COLOR_H
#define CREACT_RENDER_STYLE_COLOR_H

#include "core/math.h"

#include <cstdint>
#include <optional>
#include <string_view>

namespace creact {
    struct Color {
        float r = 0, g = 0, b = 0, a = 1;

        static Color fromHex(uint32_t rgba);

        static std::optional<Color> parseCSS(std::string_view css);

        bool operator==(const Color &) const = default;
    };

    constexpr Color kTransparent{0, 0, 0, 0};

    bool prefersDarkText(const Color &background);

    Color textColorOn(const Color &background);

    inline Color lerpColor(const Color &a, const Color &b, float t) {
        return Color{lerp(a.r, b.r, t), lerp(a.g, b.g, t), lerp(a.b, b.b, t), lerp(a.a, b.a, t)};
    }
}

#endif
