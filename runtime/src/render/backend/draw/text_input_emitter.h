#ifndef CREACT_RENDER_BACKEND_DRAW_TEXT_INPUT_EMITTER_H
#define CREACT_RENDER_BACKEND_DRAW_TEXT_INPUT_EMITTER_H

#include "render/backend/draw/draw_buffers.h"
#include "render/backend/draw/node_geometry.h"
#include "render/backend/draw/text_emitter.h"
#include "render/primitive_node.h"

namespace creact {
    void emitTextInput(PrimitiveNode &node, float opacity, DrawOffset offset, TextEmitter &text, DrawBuffers &out);
}

#endif
