#ifndef CREACT_RENDER_BACKEND_DRAW_FOCUS_RING_EMITTER_H
#define CREACT_RENDER_BACKEND_DRAW_FOCUS_RING_EMITTER_H

#include "render/backend/draw/draw_buffers.h"
#include "render/backend/draw/node_geometry.h"
#include "render/primitive_node.h"

namespace creact {
    bool showsFocusRing(const PrimitiveNode::Paint &paint);

    float focusRingExtent(const PrimitiveNode::Paint &paint);

    void emitFocusRing(const PrimitiveNode &node, float opacity, DrawOffset offset, DrawBuffers &out);
}

#endif
