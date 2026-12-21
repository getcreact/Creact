#ifndef CREACT_LAYOUT_SCROLL_PHYSICS_H
#define CREACT_LAYOUT_SCROLL_PHYSICS_H

#include "render/primitive_node.h"

#include "creact/creact.hpp"

#include <cstdint>

namespace creact {
    struct ScrollPhysics {
        enum class Wheel : uint8_t { Animate, Jump };

        Wheel wheel = Wheel::Animate;
        bool elasticTouch = false;
        bool elasticPrecise = false;
        float friction = 4.0f;
        float minFlingVelocity = 50.0f;
        float maxFlingVelocity = 8000.0f;
        bool reducedMotion = false;
        bool overlayScrollbars = false;
        bool darkScheme = false;
    };

    ScrollPhysics scrollPhysicsFor(const PlatformConventions *conventions);

    OverscrollBehavior overscrollBehavior(const PrimitiveNode *n, ScrollAxis axis);

    void stopScrollMotion(PrimitiveNode *n);

    float scrollDestinationX(const PrimitiveNode *n);

    float scrollDestinationY(const PrimitiveNode *n);

    void animateScrollTo(PrimitiveNode *n, float x, float y, float durationSeconds, bool easeInOut);

    void animateScrollBy(PrimitiveNode *n, float dx, float dy, const ScrollPhysics &physics);

    void smoothScrollTo(PrimitiveNode *n, float x, float y, const ScrollPhysics &physics);

    float smoothScrollDuration(float distance);

    float rubberBand(float pos, float delta, float maxScroll, float viewport, bool elastic);

    void noteScrolled(PrimitiveNode *n);
}

#endif
