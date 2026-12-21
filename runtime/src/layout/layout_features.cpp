#include "layout/layout_features.h"

#include "layout/layout_context.h"
#include "layout/layout_impl.h"
#include "layout/yoga/display_mode.h"
#include "layout/yoga/preferred_size.h"
#include "render/primitive_node.h"

#include <vector>

namespace creact {
    namespace {
        void addLayoutFeatures(LayoutFeatures &total, const LayoutFeatures &node) {
            total.outOfFlowNodes += node.outOfFlowNodes;
            total.mixedLengthSlots += node.mixedLengthSlots;
            total.percentHeightNodes += node.percentHeightNodes;
            total.fixedNodes += node.fixedNodes;
            total.topLayerNodes += node.topLayerNodes;
        }

        void removeLayoutFeatures(LayoutFeatures &total, const LayoutFeatures &node) {
            total.outOfFlowNodes -= node.outOfFlowNodes;
            total.mixedLengthSlots -= node.mixedLengthSlots;
            total.percentHeightNodes -= node.percentHeightNodes;
            total.fixedNodes -= node.fixedNodes;
            total.topLayerNodes -= node.topLayerNodes;
        }

        void trackNode(std::vector<PrimitiveNode *> &nodes, PrimitiveNode *node, bool had, bool has) {
            if (has && !had) nodes.push_back(node);
            else if (had && !has) std::erase(nodes, node);
        }

        void trackNodeLists(Layout::Impl &impl, PrimitiveNode *node, const LayoutFeatures &before,
                            const LayoutFeatures &after) {
            trackNode(impl.mixedLengthNodes, node, before.mixedLengthSlots != 0, after.mixedLengthSlots != 0);
            trackNode(impl.percentHeightNodes, node, before.percentHeightNodes != 0, after.percentHeightNodes != 0);
        }
    }

    LayoutFeatures layoutFeaturesOf(const PrimitiveNode *node) {
        return LayoutFeatures{
            .outOfFlowNodes = isOutOfFlow(node->layoutSpec.position) ? size_t{1} : size_t{0},
            .mixedLengthSlots = node->mixedLengths.size(),
            .percentHeightNodes = hasPercentHeight(node) ? size_t{1} : size_t{0},
            .fixedNodes = node->layoutSpec.position == PositionMode::Fixed ? size_t{1} : size_t{0},
            .topLayerNodes = node->topLayer != 0 ? size_t{1} : size_t{0},
        };
    }

    void trackLayoutFeatures(Layout::Impl &impl, PrimitiveNode *node, const LayoutFeatures &before) {
        const LayoutFeatures after = layoutFeaturesOf(node);
        if (after == before) return;

        removeLayoutFeatures(impl.context.features, before);
        addLayoutFeatures(impl.context.features, after);
        trackNodeLists(impl, node, before, after);
        if (after.outOfFlowNodes != before.outOfFlowNodes) impl.placementStale = true;
    }

    void forgetLayoutFeatures(Layout::Impl &impl, PrimitiveNode *node) {
        const LayoutFeatures leaving = layoutFeaturesOf(node);
        removeLayoutFeatures(impl.context.features, leaving);
        trackNodeLists(impl, node, leaving, LayoutFeatures{});
        if (leaving.outOfFlowNodes != 0) impl.placementStale = true;
    }

    bool mayHoldTopLayerNodes(const PrimitiveNode &node) {
        const LayoutContext *context = layoutContextOf(node.yoga);

        return !context || context->features.topLayerNodes != 0;
    }
}
