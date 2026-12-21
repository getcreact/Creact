#include "input/router/scroll_watcher.h"

#include "input/router/context.h"
#include "input/router/event_json.h"
#include "layout/scroll_extent.h"

#include <vector>

namespace creact {
    void ScrollWatcher::tick() {
        if (!ctx_.root) return;

        if (scannedGeneration_ != ctx_.geometryGeneration()) rescan();

        for (PrimitiveNode *node: moved()) {
            if (ctx_.alive(node)) ctx_.propagate(node, scrollJson(node->layout.scrollX, node->layout.scrollY));
        }
    }

    void ScrollWatcher::forget(const PrimitiveNode *node) {
        std::erase_if(watched_, [node](const Watched &w) { return w.node == node; });
    }

    void ScrollWatcher::rescan() {
        SeenOffsets previous;
        for (const Watched &w: watched_) previous.emplace(w.node, w.seen);

        watched_.clear();
        collect(ctx_.root, previous);
        scannedGeneration_ = ctx_.geometryGeneration();
    }

    void ScrollWatcher::collect(PrimitiveNode *node, const SeenOffsets &previous) {
        if (keepsScrollOffset(node)) {
            const auto it = previous.find(node);
            const Offset now{node->layout.scrollX, node->layout.scrollY};
            watched_.push_back(Watched{node, it != previous.end() ? it->second : now});
        }

        for (PrimitiveNode *child: node->children) collect(child, previous);
    }

    std::vector<PrimitiveNode *> ScrollWatcher::moved() {
        std::vector<PrimitiveNode *> nodes;
        for (Watched &w: watched_) {
            const Offset now{w.node->layout.scrollX, w.node->layout.scrollY};
            if (now.x == w.seen.x && now.y == w.seen.y) continue;

            w.seen = now;
            nodes.push_back(w.node);
        }

        return nodes;
    }
}
