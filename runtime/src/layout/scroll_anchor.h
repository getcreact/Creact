#ifndef CREACT_LAYOUT_SCROLL_ANCHOR_H
#define CREACT_LAYOUT_SCROLL_ANCHOR_H

namespace creact {
    struct PrimitiveNode;

    void followScrollAnchor(PrimitiveNode *n);

    void rememberScrollAnchor(PrimitiveNode *n);

    void forgetScrollAnchor(const PrimitiveNode *leaving);
}

#endif
