#ifndef CREACT_RENDER_BACKEND_DRAW_OUTLINE_EMITTER_H
#define CREACT_RENDER_BACKEND_DRAW_OUTLINE_EMITTER_H

#include "render/backend/draw/draw_buffers.h"
#include "render/backend/draw/node_geometry.h"
#include "render/primitive_node.h"

namespace creact {
    bool outlineVisible(const PrimitiveNode::Paint &paint);

    Color outlineColor(const PrimitiveNode::Paint &paint);

    float outlineExtent(const PrimitiveNode::Paint &paint);

    void emitOutline(const PrimitiveNode &node, float opacity, DrawOffset offset, DrawBuffers &out);

    void emitOutlineRing(const PrimitiveNode &node, float grow, float width, const Color &color, float opacity,
                         DrawOffset offset, DrawBuffers &out);
}

#endif
