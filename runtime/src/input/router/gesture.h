#ifndef CREACT_INPUT_ROUTER_GESTURE_H
#define CREACT_INPUT_ROUTER_GESTURE_H

#include "input/router/pointer_sample.h"
#include "input/router/velocity_tracker.h"
#include "render/primitive_node.h"

#include <cstdint>

namespace creact {
    class RouterContext;

    enum class GestureMove { Ignored, Consumed, PanStarted };

    TouchAction effectiveTouchAction(const PrimitiveNode *node);

    class GestureArbiter {
    public:
        explicit GestureArbiter(RouterContext &ctx) : ctx_(ctx) {}

        void onDown(const PointerSample &p);

        GestureMove onMove(const PointerSample &p);

        bool onUp(const PointerSample &p);

        void onCancel();

        bool takeLongPress(double nowMs);

        bool tracksOtherPointer(uint32_t pointerId) const { return active_ && pointerId != pointerId_; }

        bool suppressesClick() const { return active_ && (movedPastSlop_ || caughtFling_ || longPressed_); }

        float startX() const { return startX_; }

        float startY() const { return startY_; }

        void forget(const PrimitiveNode *node);

    private:
        void catchFlings();

        bool startPan(float dx, float dy);

        void pan(float fingerDx, float fingerDy);

        void endPan();

        RouterContext &ctx_;
        VelocityTracker velocity_;
        PrimitiveNode *hit_ = nullptr;
        PrimitiveNode *panTarget_ = nullptr;
        bool active_ = false;
        bool movedPastSlop_ = false;
        bool caughtFling_ = false;
        bool longPressed_ = false;
        bool panX_ = false;
        bool panY_ = false;
        TouchAction touchAction_ = TouchAction::None;
        uint32_t pointerId_ = 0;
        double downMs_ = 0.0;
        float startX_ = 0.0f;
        float startY_ = 0.0f;
        float lastX_ = 0.0f;
        float lastY_ = 0.0f;
    };
}

#endif
