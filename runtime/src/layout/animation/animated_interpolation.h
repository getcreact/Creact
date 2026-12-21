#ifndef CREACT_LAYOUT_ANIMATION_ANIMATED_INTERPOLATION_H
#define CREACT_LAYOUT_ANIMATION_ANIMATED_INTERPOLATION_H

#include "render/style/animator.h"

namespace creact {
    bool sameAnimatedValue(AnimatableProp prop, const AnimatedValue &a, const AnimatedValue &b);

    bool canInterpolate(AnimatableProp prop, const AnimatedValue &from, const AnimatedValue &to);

    AnimatedValue interpolate(AnimatableProp prop, const AnimatedValue &from, const AnimatedValue &to, float t);
}

#endif
