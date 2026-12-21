#ifndef CREACT_INPUT_ROUTER_FOCUS_ORDER_H
#define CREACT_INPUT_ROUTER_FOCUS_ORDER_H

namespace creact {
    struct PrimitiveNode;

    PrimitiveNode *nextInTabOrder(PrimitiveNode *root, const PrimitiveNode *current, bool backward);

    bool isButtonRole(const PrimitiveNode *node);

    bool isDisabled(const PrimitiveNode *node);

    bool isDisabledInChain(const PrimitiveNode *node);

    PrimitiveNode *focusTargetFor(PrimitiveNode *hit);

    bool isActivatable(const PrimitiveNode *node);
}

#endif
