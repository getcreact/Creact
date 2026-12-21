#include "input/router/wheel.h"

#include "input/router/context.h"
#include "input/router/hover.h"
#include "input/router/scroll.h"
#include "layout/scroll_extent.h"
#include "layout/scroll_physics.h"

#include "creact/creact_event.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace creact {
    namespace {
        constexpr double kWheelLatchMs = 250.0;
        constexpr float kPreciseHoldSeconds = 0.1f;

        bool elasticAlong(const PrimitiveNode *n, ScrollAxis axis, const ScrollPhysics &physics) {
            return physics.elasticPrecise && overscrollBehavior(n, axis) != OverscrollBehavior::None;
        }

        bool applyPrecise(PrimitiveNode *n, float dx, float dy, const ScrollPhysics &physics) {
            ScrollMotion &m = n->scroll.editMotion();
            const float beforeX = n->layout.scrollX;
            const float beforeY = n->layout.scrollY;
            if (dx != 0.0f) {
                m.animX.active = false;
                n->layout.scrollVelocityX = 0.0f;
                m.elasticX = elasticAlong(n, ScrollAxis::X, physics);
                n->layout.scrollX = rubberBand(beforeX, dx, maxScrollX(n), n->layout.w, m.elasticX);
            }

            if (dy != 0.0f) {
                m.animY.active = false;
                n->layout.scrollVelocity = 0.0f;
                m.elasticY = elasticAlong(n, ScrollAxis::Y, physics);
                n->layout.scrollY = rubberBand(beforeY, dy, maxScrollY(n), n->layout.h, m.elasticY);
            }

            m.holdSeconds = kPreciseHoldSeconds;
            const bool moved = n->layout.scrollX != beforeX || n->layout.scrollY != beforeY;
            if (moved) noteScrolled(n);

            return moved;
        }

        bool applyNotch(PrimitiveNode *n, float dx, float dy, const ScrollPhysics &physics) {
            const float beforeX = scrollDestinationX(n);
            const float beforeY = scrollDestinationY(n);
            animateScrollBy(n, dx, dy, physics);

            return scrollDestinationX(n) != beforeX || scrollDestinationY(n) != beforeY;
        }
    }

    bool WheelRouter::onWheel(Point2D at, PrimitiveNode *under, const WheelInput &wheel, uint16_t modifiers,
                              double timeMs) {
        timeMs = ctx_.timeOrNow(timeMs);

        float dx = wheel.x;
        float dy = wheel.y;
        if ((modifiers & CREACT_KMOD_SHIFT) && dx == 0.0f) std::swap(dx, dy);

        PrimitiveNode *start = hover_.leaf() ? hover_.leaf() : under;
        ScrollRoute route = wheelTarget(at, start, dx, dy, timeMs, wheel.precise);
        PrimitiveNode *target = route.target;
        if (!target) return false;

        if (wheel.deltaMode == WheelDeltaMode::Page) {
            route.dx *= std::max(target->layout.w * kScrollPageFraction, 1.0f);
            route.dy *= std::max(target->layout.h * kScrollPageFraction, 1.0f);
        }

        const ScrollPhysics physics = scrollPhysicsFor(ctx_.conventions);
        const bool moved = wheel.precise ? applyPrecise(target, route.dx, route.dy, physics)
                                         : applyNotch(target, route.dx, route.dy, physics);
        if (moved) noteScrollMoved();

        return moved;
    }

    void WheelRouter::forget(const PrimitiveNode *node) {
        if (latch_ == node) latch_ = nullptr;
    }

    ScrollRoute WheelRouter::wheelTarget(Point2D at, PrimitiveNode *start, float dx, float dy, double timeMs,
                                         bool precise) {
        if (const std::optional<ScrollRoute> latched = latchedRoute(dx, dy, timeMs)) return *latched;

        const ScrollRoute route = freshRoute(at, start, dx, dy, precise);
        if (!route.target) return {};

        latch_ = route.target;
        latchMs_ = timeMs;

        return route;
    }

    bool WheelRouter::latchStillHolds(double timeMs) const {
        return ctx_.alive(latch_) && ctx_.attached(latch_) && hasScrollableOverflow(latch_) &&
               timeMs - latchMs_ < kWheelLatchMs;
    }

    std::optional<ScrollRoute> WheelRouter::latchedRoute(float dx, float dy, double timeMs) {
        if (!latchStillHolds(timeMs)) return std::nullopt;

        float lx = maxScrollX(latch_) > 0.0f ? dx : 0.0f;
        float ly = maxScrollY(latch_) > 0.0f ? dy : 0.0f;
        if (scrollsOnlySideways(latch_) && dx == 0.0f) {
            lx = dy;
            ly = 0.0f;
        }

        if (lx == 0.0f && ly == 0.0f) return std::nullopt;

        latchMs_ = timeMs;

        return ScrollRoute{latch_, lx, ly};
    }

    ScrollRoute WheelRouter::freshRoute(Point2D at, PrimitiveNode *start, float dx, float dy, bool precise) {
        if (!start) start = ctx_.hitAt(at.x, at.y);

        const ScrollRoute route = routeWheel(start, dx, dy);
        if (route.target) return route;

        if (!precise || !scrollPhysicsFor(ctx_.conventions).elasticPrecise) return {};

        const bool xAxis = std::fabs(dx) > std::fabs(dy);

        return ScrollRoute{
            nearestScrollerAlong(start, xAxis ? ScrollAxis::X : ScrollAxis::Y), xAxis ? dx : 0.0f, xAxis ? 0.0f : dy
        };
    }

    void WheelRouter::noteScrollMoved() {
        ctx_.visualDirty = true;
        ctx_.hoverDirty = true;
    }
}
