#ifndef CREACT_RENDER_BACKEND_TEXT_PAINT_GRADIENTS_H
#define CREACT_RENDER_BACKEND_TEXT_PAINT_GRADIENTS_H

#include "render/affine.h"

#include <optional>
#include <variant>

namespace creact {
    struct LinearGradient {
        Point2D p0, p1, p2;
    };

    struct RadialGradient {
        Point2D c0;
        float r0 = 0.0f;
        Point2D c1;
        float r1 = 0.0f;
    };

    struct SweepGradient {
        Point2D center;
        float startDegrees = 0.0f;
        float endDegrees = 0.0f;
    };

    using GradientGeometry = std::variant<LinearGradient, RadialGradient, SweepGradient>;

    std::optional<float> gradientPosition(const LinearGradient &g, Point2D p);

    std::optional<float> gradientPosition(const RadialGradient &g, Point2D p);

    std::optional<float> gradientPosition(const SweepGradient &g, Point2D p);
}

#endif
