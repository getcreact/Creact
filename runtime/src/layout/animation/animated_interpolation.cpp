#include "layout/animation/animated_interpolation.h"

#include "core/math.h"
#include "layout/animation/animated_length.h"
#include "layout/animation/animated_prop_kinds.h"
#include "layout/animation/paint_interpolation.h"
#include "render/style/animation/transform_interpolation.h"

#include <algorithm>

namespace creact {
    namespace {
        using P = AnimatableProp;

        float scaleOrIdentity(const AnimatedValue &v, float AnimatedValue::*axis) {
            return v.present ? v.*axis : 1.0f;
        }

        AnimatedValue interpolatedTransform(const AnimatedValue &from, const AnimatedValue &to, float t) {
            AnimatedValue v;
            v.transform = interpolateTransformLists(from.transform, to.transform, t);

            return v;
        }

        void interpolateShadows(const AnimatedValue &from, const AnimatedValue &to, float t, AnimatedValue &v) {
            for (size_t i = 0; i < kMaxShadows; ++i)
                v.shadows[i] = interpolateShadow(from.shadows[i], to.shadows[i], t);
        }

        void interpolateCorners(const AnimatedValue &from, const AnimatedValue &to, float t, AnimatedValue &v) {
            for (size_t i = 0; i < 4; ++i) v.corners[i] = interpolateCorner(from.corners[i], to.corners[i], t);
        }

        void interpolateScalars(P prop, const AnimatedValue &from, const AnimatedValue &to, float t, AnimatedValue &v) {
            switch (prop) {
                case P::Opacity: v.scalar = clamp01(lerp(from.scalar, to.scalar, t)); break;
                case P::Translate:
                    v.present = from.present || to.present;
                    v.lp[0] = lerpLength(from.lp[0], to.lp[0], t);
                    v.lp[1] = lerpLength(from.lp[1], to.lp[1], t);
                    break;
                case P::Rotate:
                    v.present = from.present || to.present;
                    v.scalar = lerp(from.scalar, to.scalar, t);
                    break;
                case P::Scale:
                    v.present = from.present || to.present;
                    v.scalar = lerp(scaleOrIdentity(from, &AnimatedValue::scalar),
                                    scaleOrIdentity(to, &AnimatedValue::scalar), t);
                    v.scalar2 = lerp(scaleOrIdentity(from, &AnimatedValue::scalar2),
                                     scaleOrIdentity(to, &AnimatedValue::scalar2), t);
                    break;
                case P::TransformOrigin:
                    v.lp[0] = lerpLength(from.lp[0], to.lp[0], t);
                    v.lp[1] = lerpLength(from.lp[1], to.lp[1], t);
                    break;
                case P::BorderRadius: interpolateCorners(from, to, t, v); break;
                case P::BorderWidth:
                case P::FlexGrow:
                case P::FlexShrink: v.scalar = lerpNonNegative(from.scalar, to.scalar, t); break;
                default: v.scalar = lerp(from.scalar, to.scalar, t); break;
            }
        }
    }

    bool sameAnimatedValue(AnimatableProp prop, const AnimatedValue &a, const AnimatedValue &b) {
        if (const LengthAccess la = lengthAccessOf(prop); la.isLength()) return sameAnimatedLength(la, a, b);

        if (paintColorOf(prop)) return a.color == b.color;

        if (isShadowProp(prop)) return std::ranges::equal(a.shadows, b.shadows, sameShadow);

        switch (prop) {
            case P::Transform: return a.transform == b.transform;
            case P::Translate: return a.present == b.present && a.lp[0] == b.lp[0] && a.lp[1] == b.lp[1];
            case P::Rotate: return a.present == b.present && a.scalar == b.scalar;
            case P::Scale: return a.present == b.present && a.scalar == b.scalar && a.scalar2 == b.scalar2;
            case P::TransformOrigin: return a.lp[0] == b.lp[0] && a.lp[1] == b.lp[1];
            case P::BorderRadius: return sameCorners(a, b);
            default: return a.scalar == b.scalar;
        }
    }

    bool canInterpolate(AnimatableProp prop, const AnimatedValue &from, const AnimatedValue &to) {
        if (const LengthAccess la = lengthAccessOf(prop); la.isLength()) return canInterpolateLength(la, from, to);

        if (isShadowProp(prop)) return shadowsInterpolable(from, to);

        return prop != P::BorderRadius || cornersInterpolable(from, to);
    }

    AnimatedValue interpolate(AnimatableProp prop, const AnimatedValue &from, const AnimatedValue &to, float t) {
        if (const LengthAccess la = lengthAccessOf(prop); la.isLength()) return interpolateLength(la, from, to, t);

        if (prop == P::Transform) return interpolatedTransform(from, to, t);

        AnimatedValue v = to;
        if (paintColorOf(prop)) {
            v.color = interpolateColor(from.color, to.color, t);
        } else if (isShadowProp(prop)) {
            interpolateShadows(from, to, t, v);
        } else if (borderSideOf(prop)) {
            v.present = true;
            v.scalar = lerpNonNegative(from.scalar, to.scalar, t);
        } else {
            interpolateScalars(prop, from, to, t, v);
        }

        return v;
    }
}
