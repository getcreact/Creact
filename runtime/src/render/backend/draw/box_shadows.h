#ifndef CREACT_RENDER_BACKEND_DRAW_BOX_SHADOWS_H
#define CREACT_RENDER_BACKEND_DRAW_BOX_SHADOWS_H

#include "render/backend/draw/box_paint.h"
#include "render/backend/draw/draw_buffers.h"
#include "render/backend/draw/node_geometry.h"
#include "render/primitive_node.h"

namespace creact {
    bool anyBoxShadow(const PrimitiveNode::Paint &paint);

    void emitOuterShadows(const PrimitiveNode &node, bool castsDropShadow, float opacity, DrawOffset offset,
                          DrawBuffers &out);

    void emitInsetShadows(const PrimitiveNode &node, const Borders &borders, float opacity, DrawOffset offset,
                          DrawBuffers &out);
}

#endif
