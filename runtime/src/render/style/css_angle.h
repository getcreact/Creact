#ifndef CREACT_RENDER_STYLE_CSS_ANGLE_H
#define CREACT_RENDER_STYLE_CSS_ANGLE_H

#include <numbers>
#include <optional>
#include <string_view>

namespace creact {
    constexpr float kPi = std::numbers::pi_v<float>;

    std::optional<float> cssAngleToRadians(std::string_view unit, float value);

    std::optional<float> cssAngleToDegrees(std::string_view unit, float value);
}

#endif
