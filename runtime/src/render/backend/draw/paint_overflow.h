#ifndef CREACT_RENDER_BACKEND_DRAW_PAINT_OVERFLOW_H
#define CREACT_RENDER_BACKEND_DRAW_PAINT_OVERFLOW_H

#include "render/primitive_node.h"

namespace creact {
    float paintOverflow(const PrimitiveNode &node);

    bool plainPaint(const PrimitiveNode::Paint &paint);
}

#endif
