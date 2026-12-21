#ifndef CREACT_RENDER_STYLE_ANIMATION_EASING_H
#define CREACT_RENDER_STYLE_ANIMATION_EASING_H

#include <cstdint>
#include <vector>

namespace creact {
    enum class EasingKind : uint8_t {
        Linear,
        CubicBezier,
        Steps,
        LinearPoints,
    };

    enum class StepPosition : uint8_t {
        JumpStart,
        JumpEnd,
        JumpNone,
        JumpBoth,
    };

    struct LinearStop {
        double input = 0;
        double output = 0;

        bool operator==(const LinearStop &) const = default;
    };

    struct Easing {
        EasingKind kind = EasingKind::CubicBezier;
        double x1 = 0.25, y1 = 0.1, x2 = 0.25, y2 = 1.0;
        int steps = 1;
        StepPosition position = StepPosition::JumpEnd;
        std::vector<LinearStop> points;

        static Easing linear();

        static Easing cubicBezier(double x1, double y1, double x2, double y2);

        static Easing stepsOf(int count, StepPosition position);

        bool operator==(const Easing &o) const;
    };

    double easeApply(const Easing &easing, double t, bool beforeFlag = false);
}

#endif
