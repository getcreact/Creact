#ifndef CREACT_RENDER_STYLE_ANIMATION_TRANSITION_SPEC_H
#define CREACT_RENDER_STYLE_ANIMATION_TRANSITION_SPEC_H

#include "render/style/animation/animatable_prop.h"
#include "render/style/animation/easing.h"

#include <cstddef>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace creact {
    struct TransitionSpec {
        std::string name;
        AnimatablePropSet props;
        bool all = false;
        bool none = false;
        double durationMs = 0;
        double delayMs = 0;
        Easing easing;

        bool covers(AnimatableProp prop) const;
    };

    struct TransitionLonghands {
        std::string property;
        std::string duration;
        std::string timingFunction;
        std::string delay;
    };

    std::vector<TransitionSpec> composeTransitionSpecs(std::string_view shorthand,
                                                       const TransitionLonghands &longhands);

    std::vector<TransitionSpec> parseTransitionSpecs(std::string_view s);

    const TransitionSpec *findTransitionFor(std::span<const TransitionSpec> specs, AnimatableProp prop);

    AnimatablePropSet coveredProps(std::span<const TransitionSpec> specs);

    void resetTransitionWarningsForTesting();

    size_t transitionWarningCountForTesting();
}

#endif
