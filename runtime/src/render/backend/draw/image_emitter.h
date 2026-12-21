#ifndef CREACT_RENDER_BACKEND_DRAW_IMAGE_EMITTER_H
#define CREACT_RENDER_BACKEND_DRAW_IMAGE_EMITTER_H

#include "render/backend/draw/draw_buffers.h"
#include "render/backend/draw/node_geometry.h"
#include "render/primitive_node.h"

namespace creact {
    void emitImageDropShadow(const PrimitiveNode &node, void *texture, float opacity, DrawOffset offset,
                             DrawBuffers &out);

    void emitImage(const PrimitiveNode &node, void *texture, float opacity, DrawOffset offset, DrawBuffers &out);

    void emitNineSlice(const PrimitiveNode &node, void *texture, float opacity, DrawOffset offset, DrawBuffers &out);
}

#endif
