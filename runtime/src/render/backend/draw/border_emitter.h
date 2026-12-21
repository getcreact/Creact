#ifndef CREACT_RENDER_BACKEND_DRAW_BORDER_EMITTER_H
#define CREACT_RENDER_BACKEND_DRAW_BORDER_EMITTER_H

#include "render/backend/draw/box_paint.h"
#include "render/backend/draw/draw_buffers.h"
#include "render/backend/draw/node_geometry.h"
#include "render/primitive_node.h"

namespace creact {
    void emitSeparateBorders(const PrimitiveNode &node, const Borders &borders, float opacity, DrawOffset offset,
                             DrawBuffers &out);

    void emitStyledBorder(BoxInstance box, const EdgeLine (&sides)[4], float opacity, DrawBuffers &out);
}

#endif
