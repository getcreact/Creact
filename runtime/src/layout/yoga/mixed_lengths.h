#ifndef CREACT_LAYOUT_YOGA_MIXED_LENGTHS_H
#define CREACT_LAYOUT_YOGA_MIXED_LENGTHS_H

#include "layout/yoga/layout_size.h"
#include "render/primitive_node.h"

#include <span>

namespace creact {
    struct Length;

    bool assignMixedLength(PrimitiveNode *node, MixedLengthProp prop, int edge, const Length &length);

    void noteSpecificGap(PrimitiveNode *node, int gutter, bool isSet);

    bool resolveMixedLengths(std::span<PrimitiveNode *const> nodes, LayoutSize viewport);
}

#endif
