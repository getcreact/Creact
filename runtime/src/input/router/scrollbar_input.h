#ifndef CREACT_INPUT_ROUTER_SCROLLBAR_INPUT_H
#define CREACT_INPUT_ROUTER_SCROLLBAR_INPUT_H

#include "layout/scrollbar.h"
#include "render/primitive_node.h"

namespace creact {
    class RouterContext;

    class ScrollbarInput {
    public:
        explicit ScrollbarInput(RouterContext &ctx) : ctx_(ctx) {}

        bool onDown(float x, float y, int button, double timeMs);

        bool onMove(float x, float y);

        bool onUp(float x, float y, int button);

        bool dragging() const { return drag_ != nullptr; }

        void onLeave();

        void tick(double nowMs);

        void forget(const PrimitiveNode *node);

    private:
        struct Found {
            PrimitiveNode *node = nullptr;
            ScrollbarHit hit;
        };

        Found find(float x, float y) const;

        void setHover(PrimitiveNode *node, ScrollbarAxis axis);

        void page(PrimitiveNode *node, ScrollbarAxis axis, int direction);

        int towardPointer(const PrimitiveNode *node, ScrollbarAxis axis, float x, float y) const;

        void startDrag(const Found &f, float x, float y);

        void startPaging(const Found &f, float x, float y, double nowMs);

        void dragTo(float x, float y);

        void endDrag();

        RouterContext &ctx_;
        PrimitiveNode *hover_ = nullptr;
        PrimitiveNode *drag_ = nullptr;
        ScrollbarAxis dragAxis_ = ScrollbarAxis::None;
        float grab_ = 0.0f;
        PrimitiveNode *press_ = nullptr;
        ScrollbarAxis pressAxis_ = ScrollbarAxis::None;
        int pressDirection_ = 0;
        float pressX_ = 0.0f;
        float pressY_ = 0.0f;
        double nextRepeatMs_ = 0.0;
    };
}

#endif
