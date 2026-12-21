#ifndef CREACT_INPUT_ROUTER_POINTER_CAPTURE_H
#define CREACT_INPUT_ROUTER_POINTER_CAPTURE_H

#include "input/router/event_json.h"
#include "input/router/pointer_sample.h"
#include "render/primitive_node.h"

#include <cstdint>
#include <vector>

namespace creact {
    class RouterContext;

    class PointerCapture {
    public:
        explicit PointerCapture(RouterContext &ctx) : ctx_(ctx) {}

        PrimitiveNode *target() const;

        bool set(PrimitiveNode *node, const PointerSample &p);

        bool release(PrimitiveNode *node, const PointerSample &p);

        void releaseImplicit(const PointerSample &p);

        void flush();

        void forget(const PrimitiveNode *node);

        void releaseDetached();

    private:
        struct PendingEvent {
            const char *type;
            PrimitiveNode *node;
            PointerFields fields;
        };

        void queue(const char *type, PrimitiveNode *node, const PointerSample &p);

        RouterContext &ctx_;
        PrimitiveNode *node_ = nullptr;
        uint32_t pointerId_ = 0;
        std::vector<PendingEvent> pending_;
    };
}

#endif
