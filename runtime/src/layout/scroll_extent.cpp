#include "layout/scroll_extent.h"

#include "layout/scroll_anchor.h"

#include <yoga/Yoga.h>

#include <algorithm>

namespace creact {
    namespace {
        bool isLayoutChild(const PrimitiveNode *n, const PrimitiveNode *c) {
            return c && c->yoga && YGNodeGetParent(c->yoga) == n->yoga;
        }

        bool isContents(const PrimitiveNode *n) {
            return n->layoutSpec.display == DisplayMode::Contents;
        }

        template<class Fn>
        void forEachBoxChild(const PrimitiveNode *n, Fn &&fn) {
            for (const PrimitiveNode *c: n->children) {
                if (!isLayoutChild(n, c)) continue;

                if (isContents(c)) forEachBoxChild(c, fn);
                else fn(c);
            }
        }

        struct ContentExtent {
            float right = 0.0f;
            float bottom = 0.0f;

            void include(float r, float b) {
                right = std::max(right, r);
                bottom = std::max(bottom, b);
            }
        };

        ContentExtent childMarginBoxes(const PrimitiveNode *n) {
            ContentExtent extent;
            forEachBoxChild(n, [&](const PrimitiveNode *c) {
                const YGNodeRef y = c->yoga;
                extent.include(YGNodeLayoutGetLeft(y) + YGNodeLayoutGetWidth(y) + YGNodeLayoutGetMargin(y, YGEdgeRight),
                               YGNodeLayoutGetTop(y) + YGNodeLayoutGetHeight(y) +
                                   YGNodeLayoutGetMargin(y, YGEdgeBottom));
            });

            return extent;
        }

        void includeVisibleOverflow(const PrimitiveNode *box, float originX, float originY, ContentExtent &extent) {
            forEachBoxChild(box, [&](const PrimitiveNode *c) {
                const float left = originX + YGNodeLayoutGetLeft(c->yoga);
                const float top = originY + YGNodeLayoutGetTop(c->yoga);
                extent.include(left + YGNodeLayoutGetWidth(c->yoga), top + YGNodeLayoutGetHeight(c->yoga));
                if (c->overflow == OverflowMode::Visible) includeVisibleOverflow(c, left, top, extent);
            });
        }

        ContentExtent overflowExtent(const PrimitiveNode *n) {
            ContentExtent extent;
            forEachBoxChild(n, [&](const PrimitiveNode *c) {
                if (c->overflow == OverflowMode::Visible) {
                    includeVisibleOverflow(c, YGNodeLayoutGetLeft(c->yoga), YGNodeLayoutGetTop(c->yoga), extent);
                }
            });

            return extent;
        }

        void measureContent(PrimitiveNode *n) {
            const ContentExtent children = childMarginBoxes(n);
            const ContentExtent overflow = overflowExtent(n);
            const YGNodeRef y = n->yoga;
            n->layout.contentW = std::max(children.right + YGNodeLayoutGetPadding(y, YGEdgeRight), overflow.right) +
                                 YGNodeLayoutGetBorder(y, YGEdgeRight);
            n->layout.contentH = std::max(children.bottom + YGNodeLayoutGetPadding(y, YGEdgeBottom), overflow.bottom) +
                                 YGNodeLayoutGetBorder(y, YGEdgeBottom);
        }

        void clampAxis(float &pos, float &velocity, float maxScroll, float viewport, bool elastic) {
            if (maxScroll <= 0.0f) velocity = 0.0f;

            if (elastic) pos = std::clamp(pos, -viewport, maxScroll + viewport);
            else pos = std::clamp(pos, 0.0f, maxScroll);
        }
    }

    bool scrollsFromCode(OverflowMode mode) {
        return mode == OverflowMode::Scroll || mode == OverflowMode::Hidden;
    }

    bool keepsScrollOffset(const PrimitiveNode *n) {
        return scrollsFromCode(n->overflow);
    }

    float maxScrollX(const PrimitiveNode *n) {
        if (n->overflowX != OverflowMode::Scroll) return 0.0f;

        return std::max(n->layout.contentW - n->layout.w, 0.0f);
    }

    float maxScrollY(const PrimitiveNode *n) {
        if (n->overflowY != OverflowMode::Scroll) return 0.0f;

        return std::max(n->layout.contentH - n->layout.h, 0.0f);
    }

    float maxProgrammaticScrollX(const PrimitiveNode *n) {
        if (!scrollsFromCode(n->overflowX)) return 0.0f;

        return std::max(n->layout.contentW - n->layout.w, 0.0f);
    }

    float maxProgrammaticScrollY(const PrimitiveNode *n) {
        if (!scrollsFromCode(n->overflowY)) return 0.0f;

        return std::max(n->layout.contentH - n->layout.h, 0.0f);
    }

    void clampScroll(PrimitiveNode *n) {
        measureContent(n);
        followScrollAnchor(n);
        const ScrollMotion &m = n->scroll.motion();
        clampAxis(n->layout.scrollY, n->layout.scrollVelocity, maxProgrammaticScrollY(n), n->layout.h, m.elasticY);
        clampAxis(n->layout.scrollX, n->layout.scrollVelocityX, maxProgrammaticScrollX(n), n->layout.w, m.elasticX);
    }
}
