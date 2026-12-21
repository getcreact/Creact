#ifndef CREACT_INPUT_ROUTER_POINTER_H
#define CREACT_INPUT_ROUTER_POINTER_H

#include "input/router/event_json.h"
#include "input/router/pointer_capture.h"
#include "input/router/pointer_sample.h"
#include "render/primitive_node.h"

#include <cstdint>
#include <memory>
#include <optional>

namespace creact {
    class RouterContext;
    class HoverTracker;
    class FocusTracker;
    class CursorTracker;
    class TextEditingRouter;
    class GestureArbiter;
    class ScrollbarInput;

    class PointerRouter {
    public:
        PointerRouter(RouterContext &ctx, HoverTracker &hover, FocusTracker &focus, CursorTracker &cursor,
                      TextEditingRouter &editing, ScrollbarInput &scrollbars);

        ~PointerRouter();

        bool onMouseMove(const PointerSample &p);

        bool onTouchMove(const PointerSample &p);

        bool onDown(const PointerSample &p);

        bool onUp(const PointerSample &p);

        bool onCancel(const PointerSample &p);

        bool onLeaveSurface();

        void press(const PointerSample &p);

        bool release(const PointerSample &p, bool sendsClicks = true);

        void tick(double nowMs);

        bool setCapture(PrimitiveNode *node, uint32_t pointerId);

        bool releaseCapture(PrimitiveNode *node, uint32_t pointerId);

        void moveTo(float x, float y, bool dispatchMove);

        void refreshHover(bool virtualCursorMoved);

        void forget(const PrimitiveNode *node);

        void releaseDetached();

        void flushPendingMove();

    private:
        struct PendingMove {
            float x;
            float y;
        };

        bool belongsToOtherPointer(const PointerSample &p) const;

        bool isDown(uint32_t pointerId) const;

        void notePress(const PointerSample &p);

        void queueMove(const PointerSample &p);

        void sendMoves(float x, float y);

        void sendMove(PrimitiveNode *node, float x, float y, double timeMs, const NodePath *exclude = nullptr);

        void endTouchHover(const PointerSample &p);

        void cancelActive(const PointerSample &p);

        void cancelPress(const PointerSample &p);

        PointerSample captureSample(uint32_t pointerId) const;

        RouterContext &ctx_;
        HoverTracker &hover_;
        FocusTracker &focus_;
        CursorTracker &cursor_;
        TextEditingRouter &editing_;
        ScrollbarInput &scrollbars_;
        std::unique_ptr<GestureArbiter> gesture_;
        PointerCapture capture_;
        PrimitiveNode *active_ = nullptr;
        uint32_t activePointerId_ = 0;
        bool activeIsTouch_ = false;
        std::optional<PendingMove> pendingMove_;
        PointerSample last_;
        bool hasPointer_ = false;
    };
}

#endif
