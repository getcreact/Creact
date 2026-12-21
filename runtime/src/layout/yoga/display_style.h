#ifndef CREACT_LAYOUT_YOGA_DISPLAY_STYLE_H
#define CREACT_LAYOUT_YOGA_DISPLAY_STYLE_H

#include "render/primitive_node.h"

namespace creact {
    void applyDisplayStyle(PrimitiveNode *node, const PropValue &v);

    void applyContainStyle(PrimitiveNode *node, const PropValue &v);

    void applyFlexFlowStyle(PrimitiveNode *node, const PropValue &v);
}

#endif
