#include "layout/animation/paint_interpolation.h"

#include "core/math.h"

#include <algorithm>

namespace creact {
    namespace {
        ShadowSpec transparentLike(const ShadowSpec &s) {
            ShadowSpec z;
            z.present = true;
            z.inset = s.inset;
            z.r = s.r;
            z.g = s.g;
            z.b = s.b;
            z.a = 0.0f;

            return z;
        }

        ShadowSpec lerpShadow(const ShadowSpec &a, const ShadowSpec &b, float t) {
            const Color c = interpolateColor(Color{a.r, a.g, a.b, a.a}, Color{b.r, b.g, b.b, b.a}, t);
            ShadowSpec s;
            s.present = true;
            s.inset = b.inset;
            s.offsetX = lerp(a.offsetX, b.offsetX, t);
            s.offsetY = lerp(a.offsetY, b.offsetY, t);
            s.blur = lerpNonNegative(a.blur, b.blur, t);
            s.spread = lerp(a.spread, b.spread, t);
            s.r = c.r;
            s.g = c.g;
            s.b = c.b;
            s.a = c.a;

            return s;
        }

        bool sameCorner(const CornerRadius &a, const CornerRadius &b) {
            return a.value == b.value && a.percent == b.percent;
        }

        bool cornerInterpolable(const CornerRadius &a, const CornerRadius &b) {
            return a.percent == b.percent || a.value == 0.0f || b.value == 0.0f;
        }
    }

    Color interpolateColor(const Color &a, const Color &b, float t) {
        const float alpha = clamp01(lerp(a.a, b.a, t));
        if (alpha <= 0.0f) return Color{0, 0, 0, 0};

        const float r = lerp(a.r * a.a, b.r * b.a, t) / alpha;
        const float g = lerp(a.g * a.a, b.g * b.a, t) / alpha;
        const float bl = lerp(a.b * a.a, b.b * b.a, t) / alpha;

        return Color{clamp01(r), clamp01(g), clamp01(bl), alpha};
    }

    bool sameShadow(const ShadowSpec &a, const ShadowSpec &b) {
        if (a.present != b.present) return false;

        return !a.present ||
               (a.inset == b.inset && a.offsetX == b.offsetX && a.offsetY == b.offsetY && a.blur == b.blur &&
                a.spread == b.spread && a.r == b.r && a.g == b.g && a.b == b.b && a.a == b.a);
    }

    bool shadowsInterpolable(const AnimatedValue &from, const AnimatedValue &to) {
        return std::ranges::equal(from.shadows, to.shadows, [](const ShadowSpec &a, const ShadowSpec &b) {
            return !a.present || !b.present || a.inset == b.inset;
        });
    }

    ShadowSpec interpolateShadow(const ShadowSpec &a, const ShadowSpec &b, float t) {
        if (!a.present && !b.present) return {};

        return lerpShadow(a.present ? a : transparentLike(b), b.present ? b : transparentLike(a), t);
    }

    bool sameCorners(const AnimatedValue &a, const AnimatedValue &b) {
        return std::ranges::equal(a.corners, b.corners, sameCorner);
    }

    bool cornersInterpolable(const AnimatedValue &from, const AnimatedValue &to) {
        return std::ranges::equal(from.corners, to.corners, cornerInterpolable);
    }

    CornerRadius interpolateCorner(const CornerRadius &from, const CornerRadius &to, float t) {
        const bool percent = to.value != 0.0f ? to.percent : from.percent;

        return CornerRadius{lerpNonNegative(from.value, to.value, t), percent};
    }
}
