#ifndef CREACT_LAYOUT_LAYOUT_MOTION_H
#define CREACT_LAYOUT_LAYOUT_MOTION_H

#include "layout/animation/transitions.h"
#include "layout/layout.h"
#include "render/style/animation/transition_spec.h"

#include <optional>
#include <string>
#include <vector>

namespace creact {
    bool timingMayChange(const Layout::Impl &impl, const PrimitiveNode *node, const PropMap &diff,
                         const std::vector<std::string> *changedClasses);

    AnimatablePropSet transitionCandidates(const PrimitiveNode *node, bool timingChanged);

    void updateAnimator(Layout::Impl &impl, PrimitiveNode *node, const std::optional<TransitionBaseline> &baseline,
                        bool firstApply, bool timingChanged);
}

#endif
