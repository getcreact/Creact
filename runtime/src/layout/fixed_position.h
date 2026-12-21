#ifndef CREACT_LAYOUT_FIXED_POSITION_H
#define CREACT_LAYOUT_FIXED_POSITION_H

namespace creact {
    struct PrimitiveNode;

    bool isFixedPosition(const PrimitiveNode *node);

    bool isFixedContainingBlock(const PrimitiveNode *node);

    const PrimitiveNode *fixedContainingBlock(const PrimitiveNode *node);

    bool mayHoldFixedNodes(const PrimitiveNode &node);
}

#endif
