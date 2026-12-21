#ifndef CREACT_INPUT_HIT_BOUNDS_H
#define CREACT_INPUT_HIT_BOUNDS_H

#include "render/affine.h"

#include <cstdint>
#include <vector>

namespace creact {
    struct PrimitiveNode;

    class HitBoundsCache {
    public:
        bool mayContain(const PrimitiveNode &node, Point2D inNode);

        const std::vector<PrimitiveNode *> &topLayersOf(PrimitiveNode *root);

        void clear() { ++generation_; }

    private:
        struct Slot {
            const PrimitiveNode *node = nullptr;
            uint64_t generation = 0;
            AffineBounds bounds;
        };

        AffineBounds subtreeOf(const PrimitiveNode &node);

        AffineBounds childrenOf(const PrimitiveNode &node);

        Slot &slotOf(const PrimitiveNode &node);

        std::vector<Slot> slots_;
        uint64_t generation_ = 1;
        std::vector<PrimitiveNode *> layers_;
        const PrimitiveNode *layersRoot_ = nullptr;
        uint64_t layersGeneration_ = 0;
    };
}

#endif
