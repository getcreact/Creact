#include "layout/sticky.h"

#include "layout/fixed_position.h"
#include "layout/scroll_extent.h"
#include "layout/yoga/flow.h"
#include "layout/yoga/length_expr.h"
#include "layout/yoga/mixed_lengths.h"
#include "render/primitive_node.h"

#include <yoga/Yoga.h>

#include <algorithm>
#include <cmath>

namespace creact {
    namespace {
        struct Span {
            float lo = 0.0f;
            float hi = 0.0f;
        };

        struct Rect {
            Span x;
            Span y;
        };

        struct AxisInsets {
            float start = NAN;
            float end = NAN;
        };

        float lengthOf(Span s) {
            return s.hi - s.lo;
        }

        void add(StickyOffset &total, StickyOffset offset) {
            total.dx += offset.dx;
            total.dy += offset.dy;
        }

        float border(const PrimitiveNode *n, YGEdge e) {
            return n->yoga ? YGNodeLayoutGetBorder(n->yoga, e) : 0.0f;
        }

        float margin(const PrimitiveNode *n, YGEdge e) {
            return n->yoga ? YGNodeLayoutGetMargin(n->yoga, e) : 0.0f;
        }

        Rect borderBox(const PrimitiveNode *n) {
            const auto &l = n->layout;

            return {{l.x, l.x + l.w}, {l.y, l.y + l.h}};
        }

        Rect marginBox(const PrimitiveNode *n) {
            const Rect r = borderBox(n);

            return {
                {r.x.lo - margin(n, YGEdgeLeft), r.x.hi + margin(n, YGEdgeRight)},
                {r.y.lo - margin(n, YGEdgeTop), r.y.hi + margin(n, YGEdgeBottom)}
            };
        }

        Rect paddingBox(const PrimitiveNode *n) {
            const Rect r = borderBox(n);

            return {
                {r.x.lo + border(n, YGEdgeLeft), r.x.hi - border(n, YGEdgeRight)},
                {r.y.lo + border(n, YGEdgeTop), r.y.hi - border(n, YGEdgeBottom)}
            };
        }

        Rect visibleArea(const PrimitiveNode *s) {
            const Rect r = paddingBox(s);
            if (!keepsScrollOffset(s)) return r;

            const float sx = s->layout.scrollX;
            const float sy = s->layout.scrollY;

            return {{r.x.lo + sx, r.x.hi + sx}, {r.y.lo + sy, r.y.hi + sy}};
        }

        Rect contentBox(const PrimitiveNode *p) {
            const Rect r = borderBox(p);
            const auto &l = p->layout;

            return {{r.x.lo + l.padL, r.x.hi - l.padR}, {r.y.lo + l.padT, r.y.hi - l.padB}};
        }

        const PrimitiveNode *positioningParent(const PrimitiveNode *n) {
            return isFixedPosition(n) ? fixedContainingBlock(n) : n->parent;
        }

        bool scrollsOrClipsContent(const PrimitiveNode *n) {
            return n->overflow == OverflowMode::Hidden || n->overflow == OverflowMode::Scroll;
        }

        const PrimitiveNode *scrollingAncestor(const PrimitiveNode *n) {
            const PrimitiveNode *p = positioningParent(n);
            while (p && p->parent && !scrollsOrClipsContent(p)) p = positioningParent(p);

            return p;
        }

        LayoutSize viewportOf(const PrimitiveNode *n) {
            while (n->parent) n = n->parent;

            return {n->layout.w, n->layout.h};
        }

        float insetOf(const LayoutSpec &spec, InsetSide side, float base, LayoutSize viewport) {
            const InsetSpec &insets = spec.insets();
            const auto &e = insets.expr(side) ? insets.expr(side) : insets.expr(InsetSide::All);
            if (!e) return NAN;

            return e->eval(LengthContext{base, viewport.w, viewport.h});
        }

        AxisInsets axisInsets(const LayoutSpec &spec, InsetSide start, InsetSide end, float base, LayoutSize viewport) {
            return {insetOf(spec, start, base, viewport), insetOf(spec, end, base, viewport)};
        }

        Span travelWithin(Span block, Span margins) {
            return {std::min(0.0f, block.lo - margins.lo), std::max(0.0f, block.hi - margins.hi)};
        }

        float endInsetThatFits(Span box, Span view, AxisInsets insets) {
            if (std::isnan(insets.start) || std::isnan(insets.end)) return insets.end;

            return std::min(insets.end, lengthOf(view) - insets.start - lengthOf(box));
        }

        float stickAxis(Span box, Span view, Span travel, AxisInsets insets) {
            const float start = insets.start;
            const float end = endInsetThatFits(box, view, insets);
            float d = 0.0f;
            if (!std::isnan(start) && box.lo < view.lo + start) d = std::min(view.lo + start - box.lo, travel.hi);

            if (!std::isnan(end) && box.hi + d > view.hi - end) d = std::max(view.hi - end - box.hi, travel.lo);

            return d;
        }

        Rect shifted(Rect r, StickyOffset by) {
            return {{r.x.lo + by.dx, r.x.hi + by.dx}, {r.y.lo + by.dy, r.y.hi + by.dy}};
        }

        StickyOffset ancestorsOffsetWithin(const PrimitiveNode *node, const PrimitiveNode *scroller) {
            StickyOffset total;
            for (const PrimitiveNode *a = positioningParent(node); a && a != scroller; a = positioningParent(a)) {
                add(total, stickyOffsetOf(a));
            }

            return total;
        }
    }

    StickyOffset stickyOffsetOf(const PrimitiveNode *node) {
        if (!node || node->layoutSpec.position != PositionMode::Sticky) return {};

        const PrimitiveNode *containingBlock = formattingParent(node);
        const PrimitiveNode *scroller = scrollingAncestor(node);
        if (!containingBlock || !scroller) return {};

        const StickyOffset carried = ancestorsOffsetWithin(node, scroller);
        const Rect view = visibleArea(scroller);
        const Rect block = shifted(contentBox(containingBlock), carried);
        const Rect box = shifted(borderBox(node), carried);
        const Rect margins = shifted(marginBox(node), carried);
        const LayoutSpec &spec = node->layoutSpec;
        const LayoutSize viewport = viewportOf(node);
        const AxisInsets horizontal = axisInsets(spec, InsetSide::Left, InsetSide::Right, lengthOf(view.x), viewport);
        const AxisInsets vertical = axisInsets(spec, InsetSide::Top, InsetSide::Bottom, lengthOf(view.y), viewport);

        return {
            .dx = stickAxis(box.x, view.x, travelWithin(block.x, margins.x), horizontal),
            .dy = stickAxis(box.y, view.y, travelWithin(block.y, margins.y), vertical),
        };
    }

    StickyOffset accumulatedStickyOffset(const PrimitiveNode *node) {
        StickyOffset total;
        for (const PrimitiveNode *n = node; n; n = positioningParent(n)) add(total, stickyOffsetOf(n));

        return total;
    }
}
