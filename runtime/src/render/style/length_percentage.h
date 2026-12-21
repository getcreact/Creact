#ifndef CREACT_RENDER_STYLE_LENGTH_PERCENTAGE_H
#define CREACT_RENDER_STYLE_LENGTH_PERCENTAGE_H

#include <optional>
#include <string_view>

namespace creact {
    struct LengthPercentage {
        float percent = 0.0f;
        float px = 0.0f;

        float resolve(float base) const { return base * percent / 100.0f + px; }

        bool operator==(const LengthPercentage &) const = default;
    };

    constexpr LengthPercentage kCenterPosition{50.0f, 0.0f};

    std::optional<LengthPercentage> parseLengthPercentage(std::string_view s);
}

#endif
