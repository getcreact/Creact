#ifndef CREACT_INPUT_ROUTER_WHEEL_H
#define CREACT_INPUT_ROUTER_WHEEL_H

#include "input/router/scroll.h"
#include "render/affine.h"
#include "render/primitive_node.h"

#include <cstdint>
#include <optional>

namespace creact {
    class RouterContext;
    class HoverTracker;

    class WheelRouter {
    public:
        WheelRouter(RouterContext &ctx, HoverTracker &hover) : ctx_(ctx), hover_(hover) {}

        bool onWheel(Point2D at, PrimitiveNode *under, const WheelInput &wheel, uint16_t modifiers, double timeMs);

        void forget(const PrimitiveNode *node);

    private:
        ScrollRoute wheelTarget(Point2D at, PrimitiveNode *start, float dx, float dy, double timeMs, bool precise);

        std::optional<ScrollRoute> latchedRoute(float dx, float dy, double timeMs);

        ScrollRoute freshRoute(Point2D at, PrimitiveNode *start, float dx, float dy, bool precise);

        bool latchStillHolds(double timeMs) const;

        void noteScrollMoved();

        RouterContext &ctx_;
        HoverTracker &hover_;
        PrimitiveNode *latch_ = nullptr;
        double latchMs_ = 0.0;
    };
}

#endif
