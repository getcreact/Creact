#include "render/backend/draw/draw_list.h"

#include "layout/scroll_extent.h"
#include "render/backend/draw/scrollbar_emitter.h"
#include "render/node_transform.h"
#include "render/paint_order.h"
#include "render/paint_queries.h"

namespace creact {
    namespace {
        bool paintsChildren(PrimitiveType type) {
            return type == PrimitiveType::Box || type == PrimitiveType::NineSlice || type == PrimitiveType::Sprite;
        }

        bool hiddenThroughBoxless(const PrimitiveNode *child, const PrimitiveNode *parent, bool parentHidden) {
            if (!child->parent || child->parent == parent) return parentHidden;

            const PrimitiveNode *between = child->parent;

            return visibilityHidden(*between, hiddenThroughBoxless(between, parent, parentHidden));
        }
    }

    void DrawList::walkChildrenOrDefer(PrimitiveNode &n, bool visible) {
        if (paintsChildren(n.type) && (visible || !clipsChildren(n))) {
            walkChildren(n);

            return;
        }

        deferTopLayer(n);
        if (paintsChildren(n.type)) walkEscapingFixed(n);
    }

    void DrawList::walkChildren(PrimitiveNode &n) {
        if (n.children.empty()) return;

        if (clipsChildren(n)) walkClippedChildren(n);
        else walkInPaintOrder(n);
    }

    void DrawList::walkClippedChildren(PrimitiveNode &n) {
        const RoundedRect shape = overflowClipShape(n, n.layout.x - state_.offset.x, n.layout.y - state_.offset.y);
        const AffineBounds visible = intersect(transformedBounds(state_.world, shape.x, shape.y, shape.w, shape.h),
                                               visibleStack_.back());
        if (visible.empty()) {
            deferTopLayer(n);
            walkEscapingFixed(n);

            return;
        }

        applyTransform();
        buffers_.beginClip(ClipRect{shape.x, shape.y, shape.w, shape.h}, shape.radii);
        visibleStack_.push_back(visible);
        const bool scrolls = keepsScrollOffset(&n);
        const DrawOffset parentOffset = state_.offset;
        if (scrolls) {
            state_.offset.x += n.layout.scrollX;
            state_.offset.y += n.layout.scrollY;
        }

        walkInPaintOrder(n);
        state_.offset = parentOffset;
        if (scrolls && !state_.hidden) {
            applyTransform();
            emitScrollbars(n, state_.opacity, state_.offset, buffers_);
        }

        visibleStack_.pop_back();
        buffers_.endClip();
    }

    void DrawList::walkInPaintOrder(PrimitiveNode &n) {
        const bool frame = fixed_.opensFrame(n);
        if (frame) {
            fixed_.pushFrame(FixedFrame{&n, state_.offset, state_.world, buffers_.clipDepth(), visibleStack_.back()});
        }

        walkChildrenInOrder(n);
        if (frame) fixed_.popFrame();
    }

    void DrawList::walkChildrenInOrder(PrimitiveNode &n) {
        const ChildOrder childOrder = childOrderOf(n.children);
        const bool flatten = childOrder.flatten;
        if (!flatten && childOrder.sorted) {
            for (PrimitiveNode *child: n.children) walk(child);

            return;
        }

        if (paintOrderDepth_ >= paintOrderPool_.size()) paintOrderPool_.emplace_back();

        std::vector<PrimitiveNode *> &order = paintOrderPool_[paintOrderDepth_];
        sortedPaintOrder(n.children, order);
        ++paintOrderDepth_;
        const bool parentHidden = state_.hidden;
        for (PrimitiveNode *child: order) {
            if (flatten) state_.hidden = hiddenThroughBoxless(child, &n, parentHidden);
            walk(child);
        }
        state_.hidden = parentHidden;
        --paintOrderDepth_;
    }
}
