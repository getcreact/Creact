#include "input/router/scroll.h"

#include "layout/scroll_extent.h"
#include "layout/scroll_physics.h"

#include <algorithm>
#include <optional>

namespace creact {
    namespace {
        constexpr float kDefaultWheelLines = 3.0f;
        constexpr float kDefaultWheelChars = 3.0f;
        constexpr float kDefaultWheelLinePx = 100.0f / 3.0f;

        bool canMove(float pos, float maxScroll, float delta) {
            if (maxScroll <= 0.0f || delta == 0.0f) return false;

            const bool atStart = pos <= 0.0f && delta < 0.0f;
            const bool atEnd = pos >= maxScroll && delta > 0.0f;

            return !atStart && !atEnd;
        }

        bool canMoveX(const PrimitiveNode *n, float dx) {
            return canMove(scrollDestinationX(n), maxScrollX(n), dx);
        }

        bool canMoveY(const PrimitiveNode *n, float dy) {
            return canMove(scrollDestinationY(n), maxScrollY(n), dy);
        }

        bool isScrollContainer(const PrimitiveNode *n) {
            return n->overflow == OverflowMode::Scroll;
        }

        ScrollDelta afterOverscrollBehavior(const PrimitiveNode *n, ScrollDelta delta) {
            if (!hasScrollableOverflow(n)) return delta;

            if (overscrollBehavior(n, ScrollAxis::X) != OverscrollBehavior::Auto) delta.dx = 0.0f;

            if (overscrollBehavior(n, ScrollAxis::Y) != OverscrollBehavior::Auto) delta.dy = 0.0f;

            return delta;
        }

        std::optional<ScrollRoute> chainedRoute(PrimitiveNode *from, ScrollDelta delta) {
            for (PrimitiveNode *n = from; n; n = n->parent) {
                if (!isScrollContainer(n)) continue;

                const bool movesX = canMoveX(n, delta.dx);
                const bool movesY = canMoveY(n, delta.dy);
                if (movesX || movesY) return ScrollRoute{n, movesX ? delta.dx : 0.0f, movesY ? delta.dy : 0.0f};

                delta = afterOverscrollBehavior(n, delta);
                if (delta.none()) return ScrollRoute{};
            }

            return std::nullopt;
        }

        ScrollRoute sidewaysRoute(PrimitiveNode *from, float dy) {
            for (PrimitiveNode *n = from; n; n = n->parent) {
                if (!isScrollContainer(n)) continue;

                if (scrollsOnlySideways(n) && canMoveX(n, dy)) return ScrollRoute{n, dy, 0.0f};

                if (maxScrollY(n) > 0.0f) break;
            }

            return ScrollRoute{};
        }

        bool isPageScrollSetting(float linesPerNotch) {
            return linesPerNotch < 0.0f;
        }
    }

    bool hasScrollableOverflow(const PrimitiveNode *n) {
        return isScrollContainer(n) && (maxScrollX(n) > 0.0f || maxScrollY(n) > 0.0f);
    }

    bool scrollsOnlySideways(const PrimitiveNode *n) {
        return maxScrollY(n) <= 0.0f && maxScrollX(n) > 0.0f;
    }

    bool canScrollToward(const PrimitiveNode *n, float dx, float dy) {
        return isScrollContainer(n) && (canMoveX(n, dx) || canMoveY(n, dy));
    }

    bool scrollsAlong(const PrimitiveNode *n, ScrollAxis axis) {
        return isScrollContainer(n) && (axis == ScrollAxis::X ? maxScrollX(n) : maxScrollY(n)) > 0.0f;
    }

    PrimitiveNode *nearestScrollerAlong(PrimitiveNode *from, ScrollAxis axis) {
        for (PrimitiveNode *n = from; n; n = n->parent) {
            if (scrollsAlong(n, axis)) return n;
        }

        return nullptr;
    }

    ScrollRoute routeScroll(PrimitiveNode *from, float dx, float dy) {
        return chainedRoute(from, {dx, dy}).value_or(ScrollRoute{});
    }

    PrimitiveNode *nearestScrollableToward(PrimitiveNode *from, float dx, float dy) {
        return routeScroll(from, dx, dy).target;
    }

    ScrollRoute routeWheel(PrimitiveNode *from, float dx, float dy) {
        if (const std::optional<ScrollRoute> route = chainedRoute(from, {dx, dy})) return *route;

        return dx == 0.0f && dy != 0.0f ? sidewaysRoute(from, dy) : ScrollRoute{};
    }

    bool scrollBy(PrimitiveNode *node, float dx, float dy) {
        stopScrollMotion(node);
        const float beforeX = node->layout.scrollX;
        const float beforeY = node->layout.scrollY;
        node->layout.scrollX = std::clamp(beforeX + dx, 0.0f, maxScrollX(node));
        node->layout.scrollY = std::clamp(beforeY + dy, 0.0f, maxScrollY(node));
        const bool moved = node->layout.scrollX != beforeX || node->layout.scrollY != beforeY;
        if (moved) noteScrolled(node);

        return moved;
    }

    WheelInput wheelInputFor(const creact_scroll_event &ev, float scaleX, float scaleY, const PlatformConventions *c) {
        if (ev.precise) return WheelInput{ev.delta_x * scaleX, -ev.delta_y * scaleY, WheelDeltaMode::Pixel, true};

        const float lines = c && c->wheelLinesPerNotch != 0.0f ? c->wheelLinesPerNotch : kDefaultWheelLines;
        if (isPageScrollSetting(lines)) return WheelInput{ev.delta_x, -ev.delta_y, WheelDeltaMode::Page, false};

        const float linePx = c && c->wheelLinePx > 0.0f ? c->wheelLinePx : kDefaultWheelLinePx;
        const float chars = c && c->wheelCharsPerNotch > 0.0f ? c->wheelCharsPerNotch : kDefaultWheelChars;

        return WheelInput{ev.delta_x * chars * linePx, -ev.delta_y * lines * linePx, WheelDeltaMode::Pixel, false};
    }
}
