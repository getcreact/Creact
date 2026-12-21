#ifndef CREACT_LAYOUT_PAINT_BORDER_GEOMETRY_H
#define CREACT_LAYOUT_PAINT_BORDER_GEOMETRY_H

#include "render/primitive_node.h"

#include <cstddef>
#include <cstdint>

namespace creact {
    enum class BorderSide : uint8_t { Top, Right, Bottom, Left };

    enum class Corner : uint8_t { TopLeft, TopRight, BottomRight, BottomLeft };

    inline size_t sideIndex(BorderSide side) {
        return static_cast<size_t>(side);
    }

    inline size_t cornerIndex(Corner corner) {
        return static_cast<size_t>(corner);
    }

    void writeBorderWidth(PrimitiveNode *node, float width);

    void writeBorderStyle(PrimitiveNode *node, BorderSide side, BorderStyle style);

    float computedBorderWidth(const PrimitiveNode::Paint &paint, BorderSide side);

    void writeBorderSideWidth(PrimitiveNode *node, BorderSide side, float width);

    void writeCornerRadii(PrimitiveNode *node, const CornerRadius (&radii)[4]);

    void writeCornerRadius(PrimitiveNode *node, Corner corner, CornerRadius radius);

    void resolveBorderRadius(PrimitiveNode *node);
}

#endif
