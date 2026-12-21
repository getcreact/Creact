#ifndef CREACT_INPUT_ROUTER_SCROLL_WATCHER_H
#define CREACT_INPUT_ROUTER_SCROLL_WATCHER_H

#include "render/primitive_node.h"

#include <cstdint>
#include <unordered_map>
#include <vector>

namespace creact {
    class RouterContext;

    class ScrollWatcher {
    public:
        explicit ScrollWatcher(RouterContext &ctx) : ctx_(ctx) {}

        void tick();

        void forget(const PrimitiveNode *node);

    private:
        struct Offset {
            float x = 0.0f;
            float y = 0.0f;
        };

        struct Watched {
            PrimitiveNode *node = nullptr;
            Offset seen;
        };

        using SeenOffsets = std::unordered_map<const PrimitiveNode *, Offset>;

        void rescan();

        void collect(PrimitiveNode *node, const SeenOffsets &previous);

        std::vector<PrimitiveNode *> moved();

        RouterContext &ctx_;
        std::vector<Watched> watched_;
        uint64_t scannedGeneration_ = 0;
    };
}

#endif
