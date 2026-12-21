#ifndef CREACT_LAYOUT_ANIMATION_ANIMATION_TIMING_H
#define CREACT_LAYOUT_ANIMATION_ANIMATION_TIMING_H

#include "render/style/animator.h"

namespace creact {
    struct AnimationTiming {
        MotionPhase phase = MotionPhase::Idle;
        double progress = 0;
        bool hasProgress = false;
        double currentIteration = 0;
        double activeTime = 0;
        double activeDuration = 0;
    };

    AnimationTiming computeAnimationTiming(const AnimationSpec &spec, double durationMs, double delayMs,
                                           double localMs);
}

#endif
