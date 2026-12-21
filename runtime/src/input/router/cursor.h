#ifndef CREACT_INPUT_ROUTER_CURSOR_H
#define CREACT_INPUT_ROUTER_CURSOR_H

#include "render/primitive_node.h"

#include "creact/creact_event.h"

#include <functional>

namespace creact {
    class RouterContext;

    class CursorTracker {
    public:
        explicit CursorTracker(RouterContext &ctx) : ctx_(ctx) {}

        void setSink(std::function<void(creact_cursor)> sink);

        void showFor(const PrimitiveNode *hit);

    private:
        RouterContext &ctx_;
        std::function<void(creact_cursor)> sink_;
        creact_cursor last_ = CREACT_CURSOR_DEFAULT;
        bool published_ = false;
    };
}

#endif
