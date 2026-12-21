#ifndef CREACT_LAYOUT_YOGA_PREFERRED_SIZE_H
#define CREACT_LAYOUT_YOGA_PREFERRED_SIZE_H

#include "layout/yoga/yoga_lengths.h"
#include "render/primitive_node.h"

#include <span>

namespace creact {
    void writeWidth(PrimitiveNode *node, const Length &length);

    void writeHeight(PrimitiveNode *node, const Length &length);

    void writeAspectRatio(PrimitiveNode *node, float ratio);

    bool hasPercentHeight(const PrimitiveNode *node);

    void resolvePercentHeights(std::span<PrimitiveNode *const> nodes);
}

#endif
