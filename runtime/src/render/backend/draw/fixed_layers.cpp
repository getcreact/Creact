#include "render/backend/draw/fixed_layers.h"

#include <algorithm>

namespace creact {
    void FixedLayers::beginFrame(const PrimitiveNode *root) {
        root_ = root;
        holdsFixedNodes_ = root && mayHoldFixedNodes(*root);
        topLayerRoot_ = nullptr;
        topLayer_.beginFrame();
    }

    void FixedLayers::beginPass(const AffineBounds &viewport) {
        frames_.clear();
        if (root_) frames_.push_back(FixedFrame{root_, DrawOffset{}, Affine2D::identity(), 0, viewport});
    }

    std::optional<TopLayerQueue::Entry> FixedLayers::nextTopLayer() {
        const std::optional<TopLayerQueue::Entry> entry = topLayer_.popLowest();
        topLayerRoot_ = entry ? entry->node : nullptr;

        return entry;
    }

    const FixedFrame *FixedLayers::frameFor(const PrimitiveNode *node) const {
        const PrimitiveNode *cb = fixedContainingBlock(node);
        const auto it = std::find_if(frames_.rbegin(), frames_.rend(),
                                     [cb](const FixedFrame &f) { return f.node == cb; });

        return it == frames_.rend() ? nullptr : &*it;
    }

    const FixedFrame *FixedLayers::frameOrInnermost(const PrimitiveNode *node) const {
        if (const FixedFrame *found = frameFor(node)) return found;

        return frames_.empty() ? nullptr : &frames_.back();
    }
}
