#include "host/host_tree.h"

#include "input/node_coordinates.h"
#include "input/router.h"
#include "layout/sticky.h"

#include <yoga/Yoga.h>

namespace creact {
    const PrimitiveNode::Layout &HostTree::layoutOf(uint32_t handle) {
        static const PrimitiveNode::Layout kEmpty;
        const PrimitiveNode *node = nodeForHandle(handle);

        return node ? node->layout : kEmpty;
    }

    bool HostTree::setPointerCapture(uint32_t handle, uint32_t pointerId, bool capture) {
        PrimitiveNode *node = nodeForHandle(handle);

        return node && input_ && input_->setPointerCapture(node, pointerId, capture);
    }

    void HostTree::setFocus(uint32_t handle) {
        if (input_) input_->setFocus(nodeForHandle(handle));
    }

    std::optional<HostTree::NodeRect> HostTree::getNodeRect(uint32_t handle) {
        const PrimitiveNode *node = nodeForHandle(handle);
        if (!node) return std::nullopt;

        const ScreenRect r = screenBounds(node);

        return NodeRect{r.x, r.y, r.w, r.h};
    }

    std::optional<HostTree::LayoutBox> HostTree::getNodeLayoutBox(uint32_t handle) {
        const PrimitiveNode *node = nodeForHandle(handle);
        if (!node) return std::nullopt;

        const StickyOffset stick = accumulatedStickyOffset(node);
        LayoutBox box;
        box.x = node->layout.x + stick.dx;
        box.y = node->layout.y + stick.dy;
        box.w = node->layout.w;
        box.h = node->layout.h;
        if (node->yoga) {
            constexpr YGEdge kEdges[4] = {YGEdgeTop, YGEdgeRight, YGEdgeBottom, YGEdgeLeft};
            for (int i = 0; i < 4; ++i) {
                box.border[i] = YGNodeLayoutGetBorder(node->yoga, kEdges[i]);
                box.padding[i] = YGNodeLayoutGetPadding(node->yoga, kEdges[i]);
            }
        }

        return box;
    }

    std::optional<HostTree::WindowState> HostTree::getWindowState() {
        if (!input_) return std::nullopt;

        return WindowState{.focused = input_->windowFocused(), .hidden = input_->windowHidden()};
    }

    bool HostTree::getCursorVisible() {
        return input_ && input_->cursorVisible();
    }

    float HostTree::getCursorX() {
        return input_ ? input_->cursorX() : 0.0f;
    }

    float HostTree::getCursorY() {
        return input_ ? input_->cursorY() : 0.0f;
    }

    bool HostTree::getCursorHovered() {
        return input_ && input_->cursorHovered();
    }
}
