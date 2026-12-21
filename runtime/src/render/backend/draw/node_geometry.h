#ifndef CREACT_RENDER_BACKEND_DRAW_NODE_GEOMETRY_H
#define CREACT_RENDER_BACKEND_DRAW_NODE_GEOMETRY_H

#include "render/primitive_node.h"

namespace creact {
    struct DrawRect {
        float x = 0, y = 0, w = 0, h = 0;
    };

    struct DrawOffset {
        float x = 0, y = 0;
    };

    inline DrawRect nodeRect(const PrimitiveNode &n, DrawOffset offset) {
        return DrawRect{n.layout.x - offset.x, n.layout.y - offset.y, n.layout.w, n.layout.h};
    }
}

#endif
