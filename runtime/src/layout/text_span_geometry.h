#ifndef CREACT_LAYOUT_TEXT_SPAN_GEOMETRY_H
#define CREACT_LAYOUT_TEXT_SPAN_GEOMETRY_H

#include "render/primitive_node.h"

#include <vector>

namespace creact {
    PrimitiveNode *textSpanAt(PrimitiveNode &owner, float localX, float localY);

    void placeTextSpans(PrimitiveNode *owner);

    std::vector<TextSpanRect> textSpanRects(const PrimitiveNode &span);
}

#endif
