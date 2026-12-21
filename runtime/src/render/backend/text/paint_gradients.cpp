#include "render/backend/text/paint_gradients.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace creact {
    namespace {
        constexpr float kDegenerate = 1e-6f;

        Point2D minus(Point2D a, Point2D b) {
            return Point2D{a.x - b.x, a.y - b.y};
        }

        float dot(Point2D a, Point2D b) {
            return a.x * b.x + a.y * b.y;
        }

        Point2D gradientEnd(const LinearGradient &g) {
            const Point2D rotation = minus(g.p2, g.p0);
            const Point2D normal{-rotation.y, rotation.x};
            const float length = dot(normal, normal);
            if (length < kDegenerate) return g.p1;

            const float k = dot(minus(g.p1, g.p0), normal) / length;

            return Point2D{g.p0.x + normal.x * k, g.p0.y + normal.y * k};
        }

        float radiusAt(const RadialGradient &g, float t) {
            return g.r0 + t * (g.r1 - g.r0);
        }

        std::optional<float> validRoot(const RadialGradient &g, float t) {
            return std::isfinite(t) && radiusAt(g, t) >= 0.0f ? std::optional(t) : std::nullopt;
        }

        std::optional<float> largestRoot(const RadialGradient &g, float a, float b, float c) {
            if (std::fabs(a) < kDegenerate) {
                return std::fabs(b) < kDegenerate ? std::nullopt : validRoot(g, c / (2.0f * b));
            }

            const float discriminant = b * b - a * c;
            if (discriminant < 0.0f) return std::nullopt;

            const float root = std::sqrt(discriminant);
            const float hi = std::max((b + root) / a, (b - root) / a);
            const float lo = std::min((b + root) / a, (b - root) / a);
            if (const std::optional<float> t = validRoot(g, hi)) return t;

            return validRoot(g, lo);
        }
    }

    std::optional<float> gradientPosition(const LinearGradient &g, Point2D p) {
        const Point2D axis = minus(gradientEnd(g), g.p0);
        const float length = dot(axis, axis);
        if (length < kDegenerate) return std::nullopt;

        return dot(minus(p, g.p0), axis) / length;
    }

    std::optional<float> gradientPosition(const RadialGradient &g, Point2D p) {
        const Point2D centers = minus(g.c1, g.c0);
        const Point2D offset = minus(p, g.c0);
        const float dr = g.r1 - g.r0;
        const float a = dot(centers, centers) - dr * dr;
        const float b = dot(offset, centers) + g.r0 * dr;
        const float c = dot(offset, offset) - g.r0 * g.r0;

        return largestRoot(g, a, b, c);
    }

    std::optional<float> gradientPosition(const SweepGradient &g, Point2D p) {
        const float span = g.endDegrees - g.startDegrees;
        if (std::fabs(span) < kDegenerate) return std::nullopt;

        float degrees = std::atan2(p.y - g.center.y, p.x - g.center.x) * 180.0f / std::numbers::pi_v<float>;
        if (degrees < 0.0f) degrees += 360.0f;

        return (degrees - g.startDegrees) / span;
    }
}
