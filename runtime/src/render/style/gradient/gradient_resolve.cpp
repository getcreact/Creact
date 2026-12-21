#include "render/style/gradient/gradient_resolve.h"

#include "render/style/css_angle.h"
#include "render/style/gradient/gradient_stops.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <span>

namespace creact {
    namespace {
        constexpr float kTiny = 1e-4f;

        struct Radii {
            float x = 1.0f;
            float y = 1.0f;
        };

        struct SideDistances {
            float nearX, farX, nearY, farY;
        };

        SideDistances sideDistances(float cx, float cy, float w, float h) {
            const float left = std::fabs(cx);
            const float right = std::fabs(w - cx);
            const float top = std::fabs(cy);
            const float bottom = std::fabs(h - cy);

            return {std::min(left, right), std::max(left, right), std::min(top, bottom), std::max(top, bottom)};
        }

        Radii sideRadii(bool circle, float x, float y, float circleRadius) {
            return circle ? Radii{circleRadius, circleRadius} : Radii{x, y};
        }

        Radii cornerRadii(bool circle, float x, float y) {
            if (!circle) return {x * std::sqrt(2.0f), y * std::sqrt(2.0f)};

            const float r = std::hypot(x, y);

            return {r, r};
        }

        Radii explicitRadii(const GradientSpec &s, float w, float h) {
            const float x = s.sizeX.resolve(w);

            return {x, s.circle ? x : s.sizeY.resolve(h)};
        }

        Radii sizedRadii(const GradientSpec &s, const SideDistances &d, float w, float h) {
            switch (s.size) {
                case RadialSize::ClosestSide: return sideRadii(s.circle, d.nearX, d.nearY, std::min(d.nearX, d.nearY));
                case RadialSize::FarthestSide: return sideRadii(s.circle, d.farX, d.farY, std::max(d.farX, d.farY));
                case RadialSize::ClosestCorner: return cornerRadii(s.circle, d.nearX, d.nearY);
                case RadialSize::FarthestCorner: return cornerRadii(s.circle, d.farX, d.farY);
                case RadialSize::Explicit: return explicitRadii(s, w, h);
            }

            return {};
        }

        Radii radialRadii(const GradientSpec &s, float w, float h, float cx, float cy) {
            const Radii r = sizedRadii(s, sideDistances(cx, cy, w, h), w, h);

            return {std::max(r.x, kTiny), std::max(r.y, kTiny)};
        }

        float resolveLinearDirection(const GradientSpec &s, float w, float h, ResolvedGradient &g) {
            float dx = s.directionX;
            float dy = s.directionY;
            if (s.cornerX != 0 && s.cornerY != 0) {
                dx = float(s.cornerX) * h;
                dy = float(s.cornerY) * w;
                const float n = std::hypot(dx, dy);
                if (n > 0.0f) {
                    dx /= n;
                    dy /= n;
                }
            }

            const float length = std::max(std::fabs(w * dx) + std::fabs(h * dy), kTiny);
            g.dir[0] = dx / length;
            g.dir[1] = dy / length;

            return length;
        }

        float resolveCenteredShape(const GradientSpec &s, float w, float h, ResolvedGradient &g) {
            const float cx = s.centerX.resolve(w);
            const float cy = s.centerY.resolve(h);
            g.center[0] = cx - w * 0.5f;
            g.center[1] = cy - h * 0.5f;
            if (s.mode != GradientMode::Radial) {
                g.startAngle = s.angleDeg * kPi / 180.0f;

                return 1.0f;
            }

            const Radii r = radialRadii(s, w, h, cx, cy);
            g.invRadius[0] = 1.0f / r.x;
            g.invRadius[1] = 1.0f / r.y;

            return r.x;
        }

        void resolveStops(const GradientSpec &s, float length, ResolvedGradient &g) {
            std::array<GradientStop, kMaxGradientStops> stops;
            g.count = s.stopCount;
            for (size_t i = 0; i < g.count; ++i) {
                stops[i] = GradientStop{s.stops[i], s.offsets[i] + s.offsetPx[i] / length, 0.0f, s.hasOffset[i]};
            }

            resolveStopOffsets(std::span(stops.data(), g.count));
            for (size_t i = 0; i < g.count; ++i) {
                g.colors[i] = stops[i].color;
                g.offsets[i] = stops[i].offset;
            }
        }

        bool spansNothing(const ResolvedGradient &g) {
            return !(g.offsets[g.count - 1] - g.offsets[0] > kTiny);
        }
    }

    ResolvedGradient resolveGradient(const GradientSpec &s, float w, float h) {
        ResolvedGradient g;
        if (!s.valid()) return g;

        g.mode = s.mode;
        g.repeating = s.repeating;
        const float length = s.mode == GradientMode::Linear ? resolveLinearDirection(s, w, h, g)
                                                            : resolveCenteredShape(s, w, h, g);
        resolveStops(s, length, g);
        if (g.repeating && spansNothing(g)) g.repeating = false;

        return g;
    }

    void resampleGradient(ResolvedGradient &g, size_t maxStops) {
        if (g.count <= maxStops || maxStops < 2) return;

        std::array<GradientStop, kMaxGradientStops> stops;
        for (size_t i = 0; i < g.count; ++i) stops[i] = GradientStop{g.colors[i], g.offsets[i], 0.0f, true};

        std::array<GradientStop, kMaxGradientStops> fitted;
        resampleStops(std::span(stops.data(), g.count), std::span(fitted.data(), maxStops));
        for (size_t i = 0; i < maxStops; ++i) {
            g.colors[i] = fitted[i].color;
            g.offsets[i] = fitted[i].offset;
        }

        g.count = maxStops;
    }
}
