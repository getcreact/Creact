#include "input/router/gesture.h"

#include "input/router/context.h"
#include "input/router/scroll.h"
#include "layout/scroll_extent.h"
#include "layout/scroll_physics.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace creact {
    namespace {
        constexpr float kCatchVelocity = 50.0f;
        constexpr float kRailsRatio = 2.5f;

        bool moving(const PrimitiveNode *n) {
            const ScrollMotion &m = n->scroll.motion();

            return std::fabs(n->layout.scrollVelocity) > kCatchVelocity ||
                   std::fabs(n->layout.scrollVelocityX) > kCatchVelocity || m.animX.active || m.animY.active;
        }

        void releaseHold(PrimitiveNode &n) {
            if (n.scroll.hasMotion()) n.scroll.editMotion().held = false;
        }

        float flingVelocity(float fingerVelocity, const ScrollPhysics &physics) {
            const float content = std::clamp(-fingerVelocity, -physics.maxFlingVelocity, physics.maxFlingVelocity);

            return std::fabs(content) >= physics.minFlingVelocity ? content : 0.0f;
        }
    }

    TouchAction effectiveTouchAction(const PrimitiveNode *node) {
        TouchAction bits = TouchAction::Auto;
        for (const PrimitiveNode *n = node; n; n = n->parent) bits &= n->scroll.style.touchAction;

        return bits;
    }

    void GestureArbiter::onDown(const PointerSample &p) {
        if (panTarget_) endPan();

        active_ = true;
        pointerId_ = p.id;
        movedPastSlop_ = false;
        caughtFling_ = false;
        longPressed_ = false;
        panX_ = panY_ = false;
        downMs_ = ctx_.timeOrNow(p.timeMs);
        startX_ = lastX_ = p.x;
        startY_ = lastY_ = p.y;
        velocity_.reset();
        velocity_.add(downMs_, p.x, p.y);
        hit_ = ctx_.hitAt(p.x, p.y);
        touchAction_ = effectiveTouchAction(hit_);
        catchFlings();
    }

    void GestureArbiter::catchFlings() {
        for (PrimitiveNode *n = hit_; n; n = n->parent) {
            if (n->overflow != OverflowMode::Scroll || !moving(n)) continue;

            stopScrollMotion(n);
            caughtFling_ = true;
            ctx_.visualDirty = true;
        }
    }

    GestureMove GestureArbiter::onMove(const PointerSample &p) {
        if (!active_) return GestureMove::Ignored;

        velocity_.add(ctx_.timeOrNow(p.timeMs), p.x, p.y);
        const float fromX = std::exchange(lastX_, p.x);
        const float fromY = std::exchange(lastY_, p.y);
        if (panTarget_) {
            if (ctx_.alive(panTarget_)) pan(p.x - fromX, p.y - fromY);

            return GestureMove::Consumed;
        }

        const float dx = p.x - startX_;
        const float dy = p.y - startY_;
        if (movedPastSlop_ || std::hypot(dx, dy) <= ctx_.touchSlop()) return GestureMove::Ignored;

        movedPastSlop_ = true;
        if (longPressed_ || !startPan(dx, dy)) return GestureMove::Ignored;

        return GestureMove::PanStarted;
    }

    bool GestureArbiter::startPan(float dx, float dy) {
        const bool horizontal = std::fabs(dx) > std::fabs(dy);
        const bool allowX = allows(touchAction_, TouchAction::PanX);
        const bool allowY = allows(touchAction_, TouchAction::PanY);
        if (horizontal ? !allowX : !allowY) return false;

        PrimitiveNode *target = nearestScrollableToward(hit_, horizontal ? -dx : 0.0f, horizontal ? 0.0f : -dy);
        if (!target) target = nearestScrollerAlong(hit_, horizontal ? ScrollAxis::X : ScrollAxis::Y);

        if (!target) return false;

        panX_ = allowX && scrollsAlong(target, ScrollAxis::X);
        panY_ = allowY && scrollsAlong(target, ScrollAxis::Y);
        if (panX_ && panY_) {
            if (std::fabs(dx) > kRailsRatio * std::fabs(dy)) panY_ = false;
            else if (std::fabs(dy) > kRailsRatio * std::fabs(dx)) panX_ = false;
        }

        const ScrollPhysics physics = scrollPhysicsFor(ctx_.conventions);
        stopScrollMotion(target);
        ScrollMotion &m = target->scroll.editMotion();
        m.held = true;
        m.elasticX = physics.elasticTouch && overscrollBehavior(target, ScrollAxis::X) != OverscrollBehavior::None;
        m.elasticY = physics.elasticTouch && overscrollBehavior(target, ScrollAxis::Y) != OverscrollBehavior::None;
        panTarget_ = target;

        const float len = std::hypot(dx, dy);
        const float pastSlop = len > 0.0f ? std::max(0.0f, len - ctx_.touchSlop()) / len : 0.0f;
        pan(dx * pastSlop, dy * pastSlop);

        return true;
    }

    void GestureArbiter::pan(float fingerDx, float fingerDy) {
        PrimitiveNode *n = panTarget_;
        ScrollMotion &m = n->scroll.editMotion();
        const float beforeX = n->layout.scrollX;
        const float beforeY = n->layout.scrollY;
        if (panX_) n->layout.scrollX = rubberBand(beforeX, -fingerDx, maxScrollX(n), n->layout.w, m.elasticX);

        if (panY_) n->layout.scrollY = rubberBand(beforeY, -fingerDy, maxScrollY(n), n->layout.h, m.elasticY);

        if (n->layout.scrollX != beforeX || n->layout.scrollY != beforeY) noteScrolled(n);

        ctx_.visualDirty = true;
    }

    void GestureArbiter::endPan() {
        if (ctx_.alive(panTarget_)) releaseHold(*panTarget_);

        panTarget_ = nullptr;
    }

    bool GestureArbiter::onUp(const PointerSample &p) {
        if (!active_) return false;

        active_ = false;
        PrimitiveNode *n = panTarget_;
        if (!n) return false;

        const double t = ctx_.timeOrNow(p.timeMs);
        if (p.x != lastX_ || p.y != lastY_) {
            velocity_.add(t, p.x, p.y);
            if (ctx_.alive(n)) pan(p.x - lastX_, p.y - lastY_);
        }

        const Velocity v = velocity_.velocity(t);
        endPan();
        if (!ctx_.alive(n)) return true;

        const ScrollPhysics physics = scrollPhysicsFor(ctx_.conventions);
        n->scroll.editMotion().friction = physics.friction;
        if (panX_) n->layout.scrollVelocityX = flingVelocity(v.x, physics);

        if (panY_) n->layout.scrollVelocity = flingVelocity(v.y, physics);

        ctx_.visualDirty = true;

        return true;
    }

    void GestureArbiter::onCancel() {
        endPan();
        active_ = false;
    }

    bool GestureArbiter::takeLongPress(double nowMs) {
        if (!active_ || movedPastSlop_ || longPressed_ || panTarget_ || caughtFling_) return false;

        if (nowMs - downMs_ < ctx_.longPressMs()) return false;

        longPressed_ = true;

        return true;
    }

    void GestureArbiter::forget(const PrimitiveNode *node) {
        if (hit_ == node) hit_ = nullptr;

        if (panTarget_ == node) panTarget_ = nullptr;
    }
}
