#ifndef CREACT_LAYOUT_YOGA_INSET_STYLE_H
#define CREACT_LAYOUT_YOGA_INSET_STYLE_H

#include "render/primitive_node.h"

namespace creact {
    void applyInsetStyle(PrimitiveNode *node, InsetSide side, const PropValue &v);

    void applyPositionStyle(PrimitiveNode *node, const PropValue &v);
}

#endif
