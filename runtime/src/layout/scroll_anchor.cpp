#include "layout/scroll_anchor.h"

#include "layout/scroll_extent.h"
#include "render/primitive_node.h"

#include <yoga/Yoga.h>

#include <cmath>

namespace creact {
    namespace {
        constexpr int kAnchorDepth = 8;
        constexpr float kAnchorTolerance = 0.01f;

        bool isContents(const PrimitiveNode *n) {
            return n->layoutSpec.display == DisplayMode::Contents;
        }

        bool isLayoutChild(const PrimitiveNode *n, const PrimitiveNode *c) {
            return c && c->yoga && YGNodeGetParent(c->yoga) == n->yoga;
        }

        bool isInFlowChild(const PrimitiveNode *n, const PrimitiveNode *c) {
            return isLayoutChild(n, c) && YGNodeStyleGetDisplay(c->yoga) != YGDisplayNone &&
                   YGNodeStyleGetPositionType(c->yoga) != YGPositionTypeAbsolute;
        }

        const PrimitiveNode *pickAnchor(const PrimitiveNode *n, float top, int depth) {
            for (const PrimitiveNode *c: n->children) {
                if (!isInFlowChild(n, c)) continue;

                if (isContents(c)) {
                    if (const PrimitiveNode *inner = pickAnchor(c, top, depth)) return inner;

                    continue;
                }

                if (c->layout.h <= 0.0f || c->layout.y + c->layout.h <= top) continue;

                if (c->layout.y >= top || depth >= kAnchorDepth || c->overflow == OverflowMode::Scroll) return c;

                const PrimitiveNode *inner = pickAnchor(c, top, depth + 1);

                return inner ? inner : c;
            }

            return nullptr;
        }

        bool containsNode(const PrimitiveNode *ancestor, const PrimitiveNode *node) {
            for (; node; node = node->parent) {
                if (node == ancestor) return true;
            }

            return false;
        }

        bool flowsInside(const PrimitiveNode *scroller, const PrimitiveNode *node) {
            for (; node && node->parent; node = node->parent) {
                if (!isInFlowChild(node->parent, node)) return false;

                if (node->parent == scroller) return true;
            }

            return false;
        }

        void repickAnchor(PrimitiveNode *n) {
            ScrollMotion &m = n->scroll.editMotion();
            m.anchorScrollY = n->layout.scrollY;
            m.anchor = n->layout.scrollY > 0.0f ? pickAnchor(n, n->layout.y + n->layout.scrollY, 0) : nullptr;
            if (m.anchor) m.anchorTop = m.anchor->layout.y - n->layout.y;
        }

        bool canFollowAnchor(const PrimitiveNode *n) {
            const ScrollMotion &m = n->scroll.motion();
            const bool settled = !m.held && !m.animY.active && n->layout.scrollVelocity == 0.0f;

            return m.anchor && settled && n->layout.scrollY > 0.0f && scrollsFromCode(n->overflowY) &&
                   m.anchor->layout.h > 0.0f && flowsInside(n, m.anchor);
        }
    }

    void followScrollAnchor(PrimitiveNode *n) {
        if (canFollowAnchor(n)) {
            const ScrollMotion &m = n->scroll.motion();
            const float delta = (m.anchor->layout.y - n->layout.y) - m.anchorTop;
            if (std::fabs(delta) > kAnchorTolerance) n->layout.scrollY += delta;
        }

        repickAnchor(n);
    }

    void forgetScrollAnchor(const PrimitiveNode *leaving) {
        for (PrimitiveNode *a = leaving->parent; a; a = a->parent) {
            const PrimitiveNode *anchor = a->scroll.motion().anchor;
            if (anchor && containsNode(leaving, anchor)) a->scroll.editMotion().anchor = nullptr;
        }
    }

    void rememberScrollAnchor(PrimitiveNode *n) {
        if (n->layout.scrollY != n->scroll.motion().anchorScrollY) repickAnchor(n);
    }
}
