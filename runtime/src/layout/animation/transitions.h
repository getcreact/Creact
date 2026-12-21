#ifndef CREACT_LAYOUT_ANIMATION_TRANSITIONS_H
#define CREACT_LAYOUT_ANIMATION_TRANSITIONS_H

#include "layout/animation/motion_context.h"
#include "render/style/animator.h"

#include <vector>

namespace creact {
    struct BaselineProp {
        AnimatableProp prop = AnimatableProp::Opacity;
        AnimatedValue shown;
        AnimatedValue target;
        bool inFlight = false;
    };

    struct TransitionBaseline {
        std::vector<BaselineProp> props;
    };

    TransitionBaseline captureTransitionBaseline(PrimitiveNode *node, const StyleTable *styles,
                                                 const AnimatablePropSet &candidates);

    TransitionBaseline snapshotTransitionBaseline(const PrimitiveNode *node, const AnimatablePropSet &props);

    void reconcileTransitions(PrimitiveNode *node, const TransitionBaseline &baseline,
                              const std::vector<TransitionSpec> &specs, double nowMs, const MotionContext &ctx,
                              const AnimatablePropSet &skip = {});

    MotionTickResult tickTransitions(PrimitiveNode *node, double nowMs, const MotionContext &ctx);
}

#endif
