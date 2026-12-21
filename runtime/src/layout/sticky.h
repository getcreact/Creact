#ifndef CREACT_LAYOUT_STICKY_H
#define CREACT_LAYOUT_STICKY_H

namespace creact {
    struct PrimitiveNode;

    struct StickyOffset {
        float dx = 0.0f;
        float dy = 0.0f;
    };

    StickyOffset stickyOffsetOf(const PrimitiveNode *node);

    StickyOffset accumulatedStickyOffset(const PrimitiveNode *node);
}

#endif
