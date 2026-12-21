#ifndef CREACT_LAYOUT_INHERITED_PAINT_H
#define CREACT_LAYOUT_INHERITED_PAINT_H

#include "render/primitive_node.h"

namespace creact {
    float rootFontSize(const PrimitiveNode::Paint &p, float textScale);

    bool inheritMetrics(PrimitiveNode::Paint &p, const PrimitiveNode::Paint &parent, float textScale);

    void inheritAppearance(PrimitiveNode::Paint &p, const PrimitiveNode::Paint &parent);

    void resolveDecorations(PrimitiveNode *node, const PrimitiveNode::Paint *parent);
}

#endif
