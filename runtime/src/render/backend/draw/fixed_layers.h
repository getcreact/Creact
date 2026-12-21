#ifndef CREACT_RENDER_BACKEND_DRAW_FIXED_LAYERS_H
#define CREACT_RENDER_BACKEND_DRAW_FIXED_LAYERS_H

#include "layout/fixed_position.h"
#include "render/affine.h"
#include "render/backend/draw/node_geometry.h"
#include "render/primitive_node.h"
#include "render/top_layer.h"

#include <cstddef>
#include <optional>
#include <vector>

namespace creact {
    struct FixedFrame {
        const PrimitiveNode *node = nullptr;
        DrawOffset offset;
        Affine2D world;
        size_t clipDepth = 0;
        AffineBounds visible;
    };

    class FixedLayers {
    public:
        void beginFrame(const PrimitiveNode *root);

        void beginPass(const AffineBounds &viewport);

        bool defersToTopLayer(const PrimitiveNode &node) const { return inTopLayer(node) && &node != topLayerRoot_; }

        void deferToTopLayer(PrimitiveNode *node, DrawOffset offset) { topLayer_.defer(node, offset.x, offset.y); }

        void deferTopLayerWithin(const PrimitiveNode &node, DrawOffset offset) {
            topLayer_.deferWithin(node, offset.x, offset.y);
        }

        std::optional<TopLayerQueue::Entry> nextTopLayer();

        bool opensFrame(const PrimitiveNode &node) const {
            return node.parent && holdsFixedNodes_ && isFixedContainingBlock(&node);
        }

        bool holdsFixedNodes() const { return holdsFixedNodes_; }

        void pushFrame(const FixedFrame &frame) { frames_.push_back(frame); }

        void popFrame() { frames_.pop_back(); }

        const FixedFrame *frameFor(const PrimitiveNode *node) const;

        const FixedFrame *frameOrInnermost(const PrimitiveNode *node) const;

    private:
        std::vector<FixedFrame> frames_;
        TopLayerQueue topLayer_;
        const PrimitiveNode *root_ = nullptr;
        const PrimitiveNode *topLayerRoot_ = nullptr;
        bool holdsFixedNodes_ = false;
    };
}

#endif
