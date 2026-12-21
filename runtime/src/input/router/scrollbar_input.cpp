#include "input/router/scrollbar_input.h"

#include "input/node_coordinates.h"
#include "input/router/context.h"
#include "input/router/scroll.h"
#include "layout/scroll_physics.h"
#include "render/top_layer.h"

#include "creact/creact_event.h"

namespace creact {
    namespace {
        constexpr double kRepeatDelayMs = 300.0;
        constexpr double kRepeatIntervalMs = 100.0;
        constexpr float kMinGrabAlpha = 0.01f;

        float localAlong(const PrimitiveNode *node, ScrollbarAxis axis, float x, float y) {
            const Point2D local = localPoint(node, Point2D{x, y});

            return axis == ScrollbarAxis::Y ? local.y : local.x;
        }

        float thumbLead(const ScrollbarGeometry &g) {
            return g.axis == ScrollbarAxis::Y ? g.thumb.y : g.thumb.x;
        }

        float thumbLength(const ScrollbarGeometry &g) {
            return g.axis == ScrollbarAxis::Y ? g.thumb.h : g.thumb.w;
        }
    }

    ScrollbarInput::Found ScrollbarInput::find(float x, float y) const {
        for (PrimitiveNode *n = ctx_.hitAt(x, y); n; n = n->parent) {
            if (scrollbarAxes(n) != ScrollbarAxis::None) {
                const Point2D local = localPoint(n, Point2D{x, y});
                const ScrollbarHit hit = hitScrollbar(n, local.x, local.y);
                if (hit.part != ScrollbarPart::None) return Found{n, hit};
            }

            if (inTopLayer(*n)) break;
        }

        return Found{};
    }

    void ScrollbarInput::setHover(PrimitiveNode *node, ScrollbarAxis axis) {
        if (hover_ == node && (!node || node->scroll.motion().scrollbarHover == axis)) return;

        if (ctx_.alive(hover_) && hover_->scroll.hasMotion()) {
            hover_->scroll.editMotion().scrollbarHover = ScrollbarAxis::None;
        }

        hover_ = node;
        if (node) node->scroll.editMotion().scrollbarHover = axis;

        ctx_.visualDirty = true;
    }

    void ScrollbarInput::page(PrimitiveNode *node, ScrollbarAxis axis, int direction) {
        const bool vertical = axis == ScrollbarAxis::Y;
        const float distance = (vertical ? node->layout.h : node->layout.w) * kScrollPageFraction * direction;
        animateScrollBy(node, vertical ? 0.0f : distance, vertical ? distance : 0.0f,
                        scrollPhysicsFor(ctx_.conventions));
        noteScrolled(node);
        ctx_.visualDirty = true;
    }

    int ScrollbarInput::towardPointer(const PrimitiveNode *node, ScrollbarAxis axis, float x, float y) const {
        const float destination = axis == ScrollbarAxis::Y ? scrollDestinationY(node) : scrollDestinationX(node);
        const ScrollbarGeometry g = scrollbarGeometryAt(node, axis, destination);
        if (!g.visible) return 0;

        const float p = localAlong(node, axis, x, y);
        if (p < thumbLead(g)) return -1;

        if (p >= thumbLead(g) + thumbLength(g)) return 1;

        return 0;
    }

    bool ScrollbarInput::onDown(float x, float y, int button, double timeMs) {
        if (button != CREACT_POINTER_BUTTON_PRIMARY || !ctx_.root) return false;

        const Found f = find(x, y);
        if (!f.node) return false;

        const ScrollMotion &m = f.node->scroll.motion();
        if (m.overlayScrollbars && m.scrollbarAlpha < kMinGrabAlpha && !includes(m.scrollbarHover, f.hit.axis)) {
            return false;
        }

        setHover(f.node, f.hit.axis);
        if (f.hit.part == ScrollbarPart::Thumb) startDrag(f, x, y);
        else startPaging(f, x, y, ctx_.timeOrNow(timeMs));

        return true;
    }

    void ScrollbarInput::startDrag(const Found &f, float x, float y) {
        stopScrollMotion(f.node);
        const ScrollbarGeometry g = scrollbarGeometry(f.node, f.hit.axis);
        drag_ = f.node;
        dragAxis_ = f.hit.axis;
        grab_ = localAlong(f.node, f.hit.axis, x, y) - thumbLead(g);
        ScrollMotion &m = f.node->scroll.editMotion();
        m.held = true;
        m.scrollbarDrag = f.hit.axis;
        noteScrolled(f.node);
        ctx_.visualDirty = true;
    }

    void ScrollbarInput::startPaging(const Found &f, float x, float y, double nowMs) {
        press_ = f.node;
        pressAxis_ = f.hit.axis;
        pressX_ = x;
        pressY_ = y;
        pressDirection_ = towardPointer(f.node, f.hit.axis, x, y);
        nextRepeatMs_ = nowMs + kRepeatDelayMs;
        if (pressDirection_ != 0) page(f.node, f.hit.axis, pressDirection_);
    }

    bool ScrollbarInput::onMove(float x, float y) {
        if (drag_) {
            dragTo(x, y);

            return true;
        }

        if (press_) {
            pressX_ = x;
            pressY_ = y;

            return true;
        }

        const Found f = ctx_.root ? find(x, y) : Found{};
        setHover(f.node, f.node ? f.hit.axis : ScrollbarAxis::None);

        return false;
    }

    void ScrollbarInput::dragTo(float x, float y) {
        if (!ctx_.alive(drag_)) {
            endDrag();

            return;
        }

        const ScrollbarGeometry g = scrollbarGeometry(drag_, dragAxis_);
        if (!g.visible) return;

        const float offset = scrollOffsetForThumb(g, localAlong(drag_, dragAxis_, x, y) - grab_);
        float &current = dragAxis_ == ScrollbarAxis::Y ? drag_->layout.scrollY : drag_->layout.scrollX;
        if (offset == current) return;

        current = offset;
        noteScrolled(drag_);
        ctx_.visualDirty = true;
    }

    bool ScrollbarInput::onUp(float x, float y, int button) {
        const bool ours = button == CREACT_POINTER_BUTTON_PRIMARY && (drag_ || press_);
        if (!ours) return false;

        endDrag();
        press_ = nullptr;
        pressDirection_ = 0;
        onMove(x, y);

        return true;
    }

    void ScrollbarInput::endDrag() {
        if (ctx_.alive(drag_)) {
            ScrollMotion &m = drag_->scroll.editMotion();
            m.held = false;
            m.scrollbarDrag = ScrollbarAxis::None;
            ctx_.visualDirty = true;
        }

        drag_ = nullptr;
        dragAxis_ = ScrollbarAxis::None;
    }

    void ScrollbarInput::onLeave() {
        if (drag_ || press_) return;

        setHover(nullptr, ScrollbarAxis::None);
    }

    void ScrollbarInput::tick(double nowMs) {
        if (!press_ || pressDirection_ == 0 || nowMs < nextRepeatMs_) return;

        if (!ctx_.alive(press_)) {
            press_ = nullptr;

            return;
        }

        nextRepeatMs_ = nowMs + kRepeatIntervalMs;
        if (towardPointer(press_, pressAxis_, pressX_, pressY_) == pressDirection_) {
            page(press_, pressAxis_, pressDirection_);
        }
    }

    void ScrollbarInput::forget(const PrimitiveNode *node) {
        if (hover_ == node) hover_ = nullptr;

        if (drag_ == node) {
            drag_ = nullptr;
            dragAxis_ = ScrollbarAxis::None;
        }

        if (press_ == node) press_ = nullptr;
    }
}
