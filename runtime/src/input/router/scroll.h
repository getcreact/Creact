#ifndef CREACT_INPUT_ROUTER_SCROLL_H
#define CREACT_INPUT_ROUTER_SCROLL_H

#include "input/router/wheel_delta_mode.h"
#include "render/primitive_node.h"

#include "creact/creact.hpp"
#include "creact/creact_event.h"

namespace creact {
    constexpr float kScrollPageFraction = 0.875f;

    struct ScrollRoute {
        PrimitiveNode *target = nullptr;
        float dx = 0.0f;
        float dy = 0.0f;
    };

    struct ScrollDelta {
        float dx = 0.0f;
        float dy = 0.0f;

        bool none() const { return dx == 0.0f && dy == 0.0f; }
    };

    struct WheelInput {
        float x = 0.0f;
        float y = 0.0f;
        WheelDeltaMode deltaMode = WheelDeltaMode::Pixel;
        bool precise = false;
    };

    bool hasScrollableOverflow(const PrimitiveNode *n);

    bool scrollsOnlySideways(const PrimitiveNode *n);

    bool canScrollToward(const PrimitiveNode *n, float dx, float dy);

    bool scrollsAlong(const PrimitiveNode *n, ScrollAxis axis);

    PrimitiveNode *nearestScrollerAlong(PrimitiveNode *from, ScrollAxis axis);

    PrimitiveNode *nearestScrollableToward(PrimitiveNode *from, float dx, float dy);

    ScrollRoute routeScroll(PrimitiveNode *from, float dx, float dy);

    ScrollRoute routeWheel(PrimitiveNode *from, float dx, float dy);

    bool scrollBy(PrimitiveNode *node, float dx, float dy);

    WheelInput wheelInputFor(const creact_scroll_event &ev, float scaleX, float scaleY,
                             const PlatformConventions *conventions);
}

#endif
