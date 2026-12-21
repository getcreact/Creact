#include "render/style/css_angle.h"

#include "render/style/css_scan.h"

namespace creact {
    std::optional<float> cssAngleToRadians(std::string_view unit, float value) {
        if (unit.empty() || cssIEquals(unit, "deg")) return value * (kPi / 180.0f);

        if (cssIEquals(unit, "rad")) return value;

        if (cssIEquals(unit, "turn")) return value * (2.0f * kPi);

        if (cssIEquals(unit, "grad")) return value * (kPi / 200.0f);

        return std::nullopt;
    }

    std::optional<float> cssAngleToDegrees(std::string_view unit, float value) {
        if (unit.empty() || cssIEquals(unit, "deg")) return value;

        if (cssIEquals(unit, "turn")) return value * 360.0f;

        if (cssIEquals(unit, "rad")) return value * (180.0f / kPi);

        if (cssIEquals(unit, "grad")) return value * 0.9f;

        return std::nullopt;
    }
}
