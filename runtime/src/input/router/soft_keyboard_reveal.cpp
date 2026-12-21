#include "input/router/soft_keyboard_reveal.h"

#include "input/node_coordinates.h"
#include "input/router/scroll.h"
#include "render/primitive_node.h"

namespace creact {
    namespace {
        float hiddenBelow(const PrimitiveNode *node, float visibleBottom) {
            return localToScreen(node, Point2D{0.0f, node->layout.h}).y - visibleBottom;
        }
    }

    bool revealAboveSoftKeyboard(PrimitiveNode *node, float visibleBottom) {
        bool moved = false;
        for (PrimitiveNode *s = node->parent; s; s = s->parent) {
            const float hidden = hiddenBelow(node, visibleBottom);
            if (hidden <= 0.0f) break;

            if (hasScrollableOverflow(s) && scrollBy(s, 0.0f, hidden)) moved = true;
        }

        return moved;
    }
}
