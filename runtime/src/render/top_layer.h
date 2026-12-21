#ifndef CREACT_RENDER_TOP_LAYER_H
#define CREACT_RENDER_TOP_LAYER_H

#include "render/primitive_node.h"

#include <optional>
#include <string_view>
#include <vector>

namespace creact {
    inline bool inTopLayer(const PrimitiveNode &n) {
        return n.topLayer != 0;
    }

    bool applyTopLayerKey(PrimitiveNode &node, std::string_view key, const PropValue &v);

    std::vector<PrimitiveNode *> topLayerNodes(PrimitiveNode *root);

    PrimitiveNode *topmostModal(const std::vector<PrimitiveNode *> &layers);

    struct FocusScope {
        const PrimitiveNode *modal = nullptr;

        bool contains(const PrimitiveNode *node) const;
    };

    FocusScope focusScopeOf(PrimitiveNode *root);

    class TopLayerQueue {
    public:
        struct Entry {
            PrimitiveNode *node = nullptr;
            float offsetX = 0.0f;
            float offsetY = 0.0f;
        };

        void beginFrame();

        void defer(PrimitiveNode *node, float offsetX, float offsetY);

        void deferWithin(const PrimitiveNode &parent, float offsetX, float offsetY);

        std::optional<Entry> popLowest();

    private:
        std::vector<Entry> pending_;
    };
}

#endif
