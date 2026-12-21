#ifndef CREACT_LAYOUT_SCROLL_EXTENT_H
#define CREACT_LAYOUT_SCROLL_EXTENT_H

#include "render/primitive_node.h"

namespace creact {
    bool scrollsFromCode(OverflowMode mode);

    bool keepsScrollOffset(const PrimitiveNode *n);

    void clampScroll(PrimitiveNode *n);

    float maxScrollX(const PrimitiveNode *n);

    float maxScrollY(const PrimitiveNode *n);

    float maxProgrammaticScrollX(const PrimitiveNode *n);

    float maxProgrammaticScrollY(const PrimitiveNode *n);
}

#endif
