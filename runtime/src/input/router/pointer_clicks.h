#ifndef CREACT_INPUT_ROUTER_POINTER_CLICKS_H
#define CREACT_INPUT_ROUTER_POINTER_CLICKS_H

#include "input/router/pointer_sample.h"
#include "render/primitive_node.h"

namespace creact {
    class RouterContext;

    PrimitiveNode *sharedAncestor(const RouterContext &ctx, PrimitiveNode *pressed, PrimitiveNode *hit);

    void sendClicks(RouterContext &ctx, PrimitiveNode *target, const PointerSample &p);

    void sendLongPressMenu(RouterContext &ctx, PrimitiveNode *target, const PointerSample &p);
}

#endif
