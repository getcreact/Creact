#ifndef CREACT_LAYOUT_LAYOUT_FEATURES_H
#define CREACT_LAYOUT_LAYOUT_FEATURES_H

#include <cstddef>

namespace creact {
    struct PrimitiveNode;

    struct LayoutFeatures {
        size_t outOfFlowNodes = 0;
        size_t mixedLengthSlots = 0;
        size_t percentHeightNodes = 0;
        size_t fixedNodes = 0;
        size_t topLayerNodes = 0;

        bool operator==(const LayoutFeatures &) const = default;
    };

    LayoutFeatures layoutFeaturesOf(const PrimitiveNode *node);
    bool mayHoldTopLayerNodes(const PrimitiveNode &node);
}

#endif
