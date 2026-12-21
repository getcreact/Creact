#ifndef CREACT_INPUT_ROUTER_HOVER_H
#define CREACT_INPUT_ROUTER_HOVER_H

#include "render/primitive_node.h"

#include <vector>

namespace creact {
    class RouterContext;

    class HoverTracker {
    public:
        explicit HoverTracker(RouterContext &ctx) : ctx_(ctx) {}

        PrimitiveNode *leaf() const { return path_.empty() ? nullptr : path_.front(); }

        void moveTo(PrimitiveNode *hit, float x, float y);

        void clear(float x, float y) { moveTo(nullptr, x, y); }

        void forget(const PrimitiveNode *node);

        void releaseDetached();

    private:
        void emitOverOut(const char *type, PrimitiveNode *node, PrimitiveNode *related, float x, float y);

        void emitLeave(PrimitiveNode *node, float x, float y);

        void emitEnter(PrimitiveNode *node, float x, float y);

        RouterContext &ctx_;
        std::vector<PrimitiveNode *> path_;
        float lastX_ = 0.0f;
        float lastY_ = 0.0f;
    };
}

#endif
