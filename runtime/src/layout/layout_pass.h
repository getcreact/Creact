#ifndef CREACT_LAYOUT_LAYOUT_PASS_H
#define CREACT_LAYOUT_LAYOUT_PASS_H

namespace creact {
    struct PrimitiveNode;

    bool layOutTree(PrimitiveNode *root, float width, float height, bool hoisting);
}

#endif
