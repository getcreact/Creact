#ifndef CREACT_RENDER_BACKEND_DRAW_BOX_PAINT_H
#define CREACT_RENDER_BACKEND_DRAW_BOX_PAINT_H

#include "render/primitive_node.h"

namespace creact {
    struct EdgeLine {
        float width = 0.0f;
        Color color;
        BorderStyle style = BorderStyle::Solid;

        bool visible() const { return width > 0.0f && color.a > 0.0f; }
    };

    struct Borders {
        EdgeLine side[4];

        bool any() const;

        bool uniformSolid() const;

        bool plainSolidSides() const;
    };

    Color backgroundFill(const PrimitiveNode::Paint &paint);

    Borders resolveBorders(const PrimitiveNode::Paint &paint);
}

#endif
