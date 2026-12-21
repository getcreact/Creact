#ifndef CREACT_LAYOUT_ANIMATION_ANIMATED_PROPS_H
#define CREACT_LAYOUT_ANIMATION_ANIMATED_PROPS_H

#include "render/style/animator.h"

namespace creact {
    AnimatedValue readAnimatedProp(const PrimitiveNode *node, AnimatableProp prop);

    bool sharesShorthandSlot(AnimatableProp prop);

    void writeAnimatedProp(PrimitiveNode *node, AnimatableProp prop, const AnimatedValue &value);
}

#endif
