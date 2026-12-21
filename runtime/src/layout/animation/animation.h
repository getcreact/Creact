#ifndef CREACT_LAYOUT_ANIMATION_ANIMATION_H
#define CREACT_LAYOUT_ANIMATION_ANIMATION_H

#include "layout/animation/motion_context.h"
#include "render/style/animator.h"

#include <vector>

namespace creact {
    void setAnimationSpecs(PrimitiveNode *node, const std::vector<AnimationSpec> &specs, const MotionContext &ctx,
                           double nowMs);

    MotionTickResult tickNodeAnimations(PrimitiveNode *node, const MotionContext &ctx, double nowMs);

    AnimatablePropSet animatedPropsOf(const PrimitiveNode *node, const MotionContext &ctx);
}

#endif
