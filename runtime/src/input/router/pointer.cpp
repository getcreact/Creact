#include "input/router/pointer.h"

#include "input/router/context.h"
#include "input/router/gesture.h"
#include "input/router/hover.h"
#include "input/router/pointer_clicks.h"
#include "input/router/pointer_fields.h"
#include "input/router/scrollbar_input.h"
#include "input/router/text_editing.h"

#include <utility>

namespace creact {
    PointerRouter::PointerRouter(RouterContext &ctx, HoverTracker &hover, FocusTracker &focus, CursorTracker &cursor,
                                 TextEditingRouter &editing, ScrollbarInput &scrollbars)
        : ctx_(ctx),
          hover_(hover),
          focus_(focus),
          cursor_(cursor),
          editing_(editing),
          scrollbars_(scrollbars),
          gesture_(std::make_unique<GestureArbiter>(ctx)),
          capture_(ctx) {
    }

    PointerRouter::~PointerRouter() = default;

    bool PointerRouter::onMouseMove(const PointerSample &p) {
        ctx_.cursor.visible = false;
        if (scrollbars_.onMove(p.x, p.y)) return true;

        queueMove(p);

        return hover_.leaf() != nullptr;
    }

    bool PointerRouter::onTouchMove(const PointerSample &p) {
        if (belongsToOtherPointer(p)) return false;

        const GestureMove move = gesture_->onMove(p);
        if (move == GestureMove::PanStarted) cancelPress(p);

        if (move != GestureMove::Ignored) return true;

        queueMove(p);

        return active_ != nullptr || hover_.leaf() != nullptr;
    }

    bool PointerRouter::onDown(const PointerSample &p) {
        if (belongsToOtherPointer(p)) return false;

        if (p.touch) {
            gesture_->onDown(p);
        } else if (scrollbars_.onDown(p.x, p.y, p.button, p.timeMs)) {
            ctx_.visualDirty = true;

            return true;
        }

        press(p);

        return active_ != nullptr;
    }

    bool PointerRouter::onUp(const PointerSample &p) {
        if (belongsToOtherPointer(p)) return false;

        if (!p.touch) return scrollbars_.onUp(p.x, p.y, p.button) || release(p);

        const bool tap = !gesture_->suppressesClick();
        const bool handled = gesture_->onUp(p) || release(p, tap);
        endTouchHover(p);

        return handled;
    }

    bool PointerRouter::onCancel(const PointerSample &p) {
        if (belongsToOtherPointer(p)) return false;

        if (p.touch) gesture_->onCancel();

        capture_.flush();
        const bool hadEither = active_ != nullptr || hover_.leaf() != nullptr;
        cancelActive(p);
        hover_.clear(last_.x, last_.y);
        if (hadEither) ctx_.visualDirty = true;

        return hadEither;
    }

    bool PointerRouter::onLeaveSurface() {
        pendingMove_.reset();
        hasPointer_ = false;
        scrollbars_.onLeave();
        hover_.clear(last_.x, last_.y);

        return false;
    }

    void PointerRouter::tick(double nowMs) {
        capture_.flush();
        scrollbars_.tick(nowMs);
        if (!gesture_->takeLongPress(nowMs) || !ctx_.alive(active_) || !activeIsTouch_) return;

        PointerSample p;
        p.x = gesture_->startX();
        p.y = gesture_->startY();
        p.id = activePointerId_;
        p.modifiers = last_.modifiers;
        p.timeMs = nowMs;
        sendLongPressMenu(ctx_, active_, p);
    }

    bool PointerRouter::setCapture(PrimitiveNode *node, uint32_t pointerId) {
        if (!ctx_.alive(node) || !ctx_.attached(node) || !isDown(pointerId)) return false;

        return capture_.set(node, captureSample(pointerId));
    }

    bool PointerRouter::releaseCapture(PrimitiveNode *node, uint32_t pointerId) {
        return capture_.release(node, captureSample(pointerId));
    }

    void PointerRouter::forget(const PrimitiveNode *node) {
        if (active_ == node) active_ = nullptr;

        capture_.forget(node);
        gesture_->forget(node);
        scrollbars_.forget(node);
    }

    void PointerRouter::releaseDetached() {
        if (active_ && !ctx_.attached(active_)) active_ = nullptr;

        capture_.releaseDetached();
    }

    bool PointerRouter::belongsToOtherPointer(const PointerSample &p) const {
        if (!p.touch) return false;

        if (active_ && activeIsTouch_) return p.id != activePointerId_;

        return gesture_->tracksOtherPointer(p.id);
    }

    bool PointerRouter::isDown(uint32_t pointerId) const {
        return (active_ && activePointerId_ == pointerId) || (last_.buttons != 0 && last_.id == pointerId);
    }

    PointerSample PointerRouter::captureSample(uint32_t pointerId) const {
        PointerSample p = last_;
        p.id = pointerId;
        p.timeMs = ctx_.nowMs();

        return p;
    }

    void PointerRouter::cancelActive(const PointerSample &p) {
        pendingMove_.reset();
        capture_.flush();
        PrimitiveNode *pressed = std::exchange(active_, nullptr);
        PrimitiveNode *captured = capture_.target();
        PrimitiveNode *target = captured ? captured : pressed;
        if (target) ctx_.propagate(target, pointerJson("pointerCancel", pointerFieldsOf(p)));

        editing_.onPointerUp();
        capture_.releaseImplicit(p);
    }

    void PointerRouter::cancelPress(const PointerSample &p) {
        cancelActive(p);
        endTouchHover(p);
        ctx_.visualDirty = true;
    }
}
