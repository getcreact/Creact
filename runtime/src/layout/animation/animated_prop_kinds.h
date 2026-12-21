#ifndef CREACT_LAYOUT_ANIMATION_ANIMATED_PROP_KINDS_H
#define CREACT_LAYOUT_ANIMATION_ANIMATED_PROP_KINDS_H

#include "layout/paint/border_geometry.h"
#include "render/primitive_node.h"
#include "render/style/animation/transition_spec.h"

#include <optional>

namespace creact {
    Color PrimitiveNode::Paint::*paintColorOf(AnimatableProp prop);

    bool isShadowProp(AnimatableProp prop);

    std::optional<BorderSide> borderSideOf(AnimatableProp prop);
}

#endif
