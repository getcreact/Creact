#ifndef CREACT_LAYOUT_YOGA_BLOCK_FLOW_H
#define CREACT_LAYOUT_YOGA_BLOCK_FLOW_H

#include "layout/yoga/yoga_lengths.h"
#include "render/primitive_node.h"

#include <yoga/Yoga.h>

namespace creact {
    void writeMargin(PrimitiveNode *node, YGEdge edge, const Length &length);

    void resolveAutoMargins(PrimitiveNode *node);

    float autoMarginShift(const PrimitiveNode *node);

    float staticPositionShift(const PrimitiveNode *node);
}

#endif
