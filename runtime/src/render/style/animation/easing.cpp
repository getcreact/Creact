#include "render/style/animation/easing.h"

#include <cmath>
#include <cstddef>
#include <optional>
#include <vector>

namespace creact {
    namespace {
        constexpr double kSolveEpsilon = 1e-9;
        constexpr double kFlatSlope = 1e-12;
        constexpr int kNewtonIterations = 8;
        constexpr int kBisectIterations = 64;

        struct Bezier {
            double cx, bx, ax, cy, by, ay;

            explicit Bezier(const Easing &e)
                : cx(3.0 * e.x1),
                  bx(3.0 * (e.x2 - e.x1) - cx),
                  ax(1.0 - cx - bx),
                  cy(3.0 * e.y1),
                  by(3.0 * (e.y2 - e.y1) - cy),
                  ay(1.0 - cy - by) {}

            double x(double t) const { return ((ax * t + bx) * t + cx) * t; }

            double y(double t) const { return ((ay * t + by) * t + cy) * t; }

            double dx(double t) const { return (3.0 * ax * t + 2.0 * bx) * t + cx; }

            std::optional<double> newtonSolveX(double x0) const {
                double t = x0;
                for (int i = 0; i < kNewtonIterations; ++i) {
                    const double err = x(t) - x0;
                    if (std::fabs(err) < kSolveEpsilon) return t;

                    const double slope = dx(t);
                    if (std::fabs(slope) < kFlatSlope) return std::nullopt;

                    t -= err / slope;
                }

                return std::nullopt;
            }

            double bisectX(double x0) const {
                double lo = 0.0;
                double hi = 1.0;
                double t = x0;
                for (int i = 0; i < kBisectIterations && lo < hi; ++i) {
                    const double v = x(t);
                    if (std::fabs(v - x0) < kSolveEpsilon) return t;

                    if (x0 > v) lo = t;
                    else hi = t;

                    t = (lo + hi) * 0.5;
                }

                return t;
            }

            double solveX(double x0) const {
                if (const std::optional<double> t = newtonSolveX(x0)) return *t;

                return bisectX(x0);
            }
        };

        double startSlope(const Easing &e) {
            if (e.x1 > 0.0) return e.y1 / e.x1;

            if (e.y1 == 0.0 && e.x2 > 0.0) return e.y2 / e.x2;

            return e.y1 == 0.0 && e.y2 == 0.0 ? 1.0 : 0.0;
        }

        double endSlope(const Easing &e) {
            if (e.x2 < 1.0) return (e.y2 - 1.0) / (e.x2 - 1.0);

            if (e.y2 == 1.0 && e.x1 < 1.0) return (e.y1 - 1.0) / (e.x1 - 1.0);

            return e.y2 == 1.0 && e.y1 == 1.0 ? 1.0 : 0.0;
        }

        double bezierAt(const Easing &e, double t) {
            if (t < 0.0) return startSlope(e) * t;

            if (t > 1.0) return 1.0 + endSlope(e) * (t - 1.0);

            if (e.x1 == e.y1 && e.x2 == e.y2) return t;

            const Bezier b(e);

            return b.y(b.solveX(t));
        }

        bool jumpsAtStart(StepPosition position) {
            return position == StepPosition::JumpStart || position == StepPosition::JumpBoth;
        }

        int jumpsOf(const Easing &e) {
            switch (e.position) {
                case StepPosition::JumpBoth: return e.steps + 1;
                case StepPosition::JumpNone: return e.steps - 1;
                default: return e.steps;
            }
        }

        double stepsAt(const Easing &e, double t, bool beforeFlag) {
            const double scaled = t * e.steps;
            double step = std::floor(scaled);
            if (jumpsAtStart(e.position)) step += 1.0;

            if (beforeFlag && std::floor(scaled) == scaled) step -= 1.0;

            if (t >= 0.0 && step < 0.0) step = 0.0;

            const int jumps = jumpsOf(e);
            if (t <= 1.0 && step > jumps) step = jumps;

            return jumps > 0 ? step / jumps : 0.0;
        }

        size_t segmentStart(const std::vector<LinearStop> &points, double t) {
            if (t >= points.back().input) return points.size() - 2;

            size_t i = 0;
            while (i + 2 < points.size() && points[i + 1].input <= t) ++i;

            return i;
        }

        double linearPointsAt(const Easing &e, double t) {
            const std::vector<LinearStop> &points = e.points;
            if (points.empty()) return t;

            if (points.size() == 1 || t == points.back().input) return points.back().output;

            const size_t i = segmentStart(points, t);
            const LinearStop &a = points[i];
            const LinearStop &b = points[i + 1];
            if (b.input == a.input) return b.output;

            return a.output + (b.output - a.output) * (t - a.input) / (b.input - a.input);
        }
    }

    Easing Easing::linear() {
        Easing e;
        e.kind = EasingKind::Linear;
        e.x1 = 0;
        e.y1 = 0;
        e.x2 = 1;
        e.y2 = 1;

        return e;
    }

    Easing Easing::cubicBezier(double x1, double y1, double x2, double y2) {
        Easing e;
        e.kind = EasingKind::CubicBezier;
        e.x1 = x1;
        e.y1 = y1;
        e.x2 = x2;
        e.y2 = y2;

        return e;
    }

    Easing Easing::stepsOf(int count, StepPosition position) {
        Easing e;
        e.kind = EasingKind::Steps;
        e.steps = count;
        e.position = position;

        return e;
    }

    bool Easing::operator==(const Easing &o) const {
        if (kind != o.kind) return false;

        switch (kind) {
            case EasingKind::Linear: return true;
            case EasingKind::CubicBezier: return x1 == o.x1 && y1 == o.y1 && x2 == o.x2 && y2 == o.y2;
            case EasingKind::Steps: return steps == o.steps && position == o.position;
            case EasingKind::LinearPoints: return points == o.points;
        }

        return false;
    }

    double easeApply(const Easing &e, double t, bool beforeFlag) {
        switch (e.kind) {
            case EasingKind::Linear: return t;
            case EasingKind::CubicBezier: return bezierAt(e, t);
            case EasingKind::Steps: return stepsAt(e, t, beforeFlag);
            case EasingKind::LinearPoints: return linearPointsAt(e, t);
        }

        return t;
    }
}
