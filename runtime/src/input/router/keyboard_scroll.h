#ifndef CREACT_INPUT_ROUTER_KEYBOARD_SCROLL_H
#define CREACT_INPUT_ROUTER_KEYBOARD_SCROLL_H

#include <cstdint>
#include <string_view>

namespace creact {
    struct PrimitiveNode;
    struct ScrollPhysics;

    bool scrollIntoViewNearest(PrimitiveNode *node);

    bool keyboardScroll(PrimitiveNode *root, PrimitiveNode *start, std::string_view key, uint16_t modifiers,
                        const ScrollPhysics &physics);
}

#endif
