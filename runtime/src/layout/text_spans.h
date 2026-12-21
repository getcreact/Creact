#ifndef CREACT_LAYOUT_TEXT_SPANS_H
#define CREACT_LAYOUT_TEXT_SPANS_H

#include "render/primitive_node.h"

#include <cstdint>
#include <functional>
#include <vector>

namespace creact {
    void applyTextRuns(PrimitiveNode *node, const PropValue &v);

    inline bool textSpansNeedBinding(const PrimitiveNode &n) {
        return n.paint.text.spansDirty;
    }

    void bindTextSpans(PrimitiveNode *owner, const std::function<PrimitiveNode *(uint32_t)> &lookup);

    void unbindTextSpanNode(PrimitiveNode *span);

    std::vector<PrimitiveNode *> textSpanNodesBelow(const PrimitiveNode *n);

    bool isSpanWithin(const std::vector<TextSpan> &spans, int32_t span, int32_t ancestor);
}

#endif
