#ifndef CREACT_LAYOUT_SCROLLBAR_H
#define CREACT_LAYOUT_SCROLLBAR_H

#include "render/primitive_node.h"

#include <cstdint>

namespace creact {
    struct ScrollbarRect {
        float x = 0.0f, y = 0.0f, w = 0.0f, h = 0.0f;

        bool contains(float px, float py) const { return px >= x && py >= y && px < x + w && py < y + h; }
    };

    struct ScrollbarGeometry {
        bool visible = false;
        ScrollbarAxis axis = ScrollbarAxis::None;
        ScrollbarRect track;
        ScrollbarRect thumb;
        float travelStart = 0.0f;
        float travel = 0.0f;
        float maxScroll = 0.0f;
    };

    enum class ScrollbarPart : uint8_t { None, Track, Thumb };

    struct ScrollbarHit {
        ScrollbarAxis axis = ScrollbarAxis::None;
        ScrollbarPart part = ScrollbarPart::None;
    };

    ScrollbarAxis scrollbarAxes(const PrimitiveNode *n);

    float scrollbarThickness(const PrimitiveNode *n, ScrollbarAxis axis);

    ScrollbarGeometry scrollbarGeometry(const PrimitiveNode *n, ScrollbarAxis axis);

    ScrollbarGeometry scrollbarGeometryAt(const PrimitiveNode *n, ScrollbarAxis axis, float offset);

    ScrollbarHit hitScrollbar(const PrimitiveNode *n, float localX, float localY);

    float scrollOffsetForThumb(const ScrollbarGeometry &g, float thumbStart);

    bool tickScrollbar(PrimitiveNode *n, float dt);
}

#endif
