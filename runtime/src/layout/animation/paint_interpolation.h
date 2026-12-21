#ifndef CREACT_LAYOUT_ANIMATION_PAINT_INTERPOLATION_H
#define CREACT_LAYOUT_ANIMATION_PAINT_INTERPOLATION_H

#include "render/style/animator.h"

namespace creact {
    Color interpolateColor(const Color &a, const Color &b, float t);

    bool sameShadow(const ShadowSpec &a, const ShadowSpec &b);

    bool shadowsInterpolable(const AnimatedValue &from, const AnimatedValue &to);

    ShadowSpec interpolateShadow(const ShadowSpec &a, const ShadowSpec &b, float t);

    bool sameCorners(const AnimatedValue &a, const AnimatedValue &b);

    bool cornersInterpolable(const AnimatedValue &from, const AnimatedValue &to);

    CornerRadius interpolateCorner(const CornerRadius &from, const CornerRadius &to, float t);
}

#endif
