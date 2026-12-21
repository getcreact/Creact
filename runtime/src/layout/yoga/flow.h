#ifndef CREACT_LAYOUT_YOGA_FLOW_H
#define CREACT_LAYOUT_YOGA_FLOW_H

#include "render/primitive_node.h"

namespace creact {
    void initYogaNode(PrimitiveNode *node);

    bool hasMeasureFunc(PrimitiveType type);

    bool formsBlockFlow(const PrimitiveNode *container);

    PrimitiveNode *formattingParent(const PrimitiveNode *node);

    void resolveContainer(PrimitiveNode *node);

    void resolveItem(PrimitiveNode *node);

    void resolveChildItems(PrimitiveNode *node);

    void resolveAfterTreeChange(PrimitiveNode *parent, PrimitiveNode *child);

    void resolveAfterRemoval(PrimitiveNode *parent, const PrimitiveNode *removed);

    bool mainAxisIsRow(const PrimitiveNode *container);
}

#endif
