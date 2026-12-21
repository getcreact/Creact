#ifndef CREACT_RENDER_BACKEND_DRAW_BOX_EMITTER_H
#define CREACT_RENDER_BACKEND_DRAW_BOX_EMITTER_H

#include "render/backend/draw/draw_buffers.h"
#include "render/backend/draw/node_geometry.h"
#include "render/primitive_node.h"

namespace creact {
    bool paintsBox(const PrimitiveNode &node);

    void emitBox(const PrimitiveNode &node, float opacity, DrawOffset offset, DrawBuffers &out,
                 DropShadowPaint dropShadow = DropShadowPaint::PerShape);
}

#endif
