#include "render/top_layer.h"

#include "core/strtod.h"
#include "layout/layout_features.h"
#include "layout/scroll_extent.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <string>

namespace creact {
    namespace {
        constexpr std::string_view kTopLayerKey = "__crTopLayer";
        constexpr std::string_view kModalKey = "__crModal";

        double numberOf(const PropValue &v) {
            if (const auto *d = std::get_if<double>(&v)) return *d;

            if (const auto *b = std::get_if<bool>(&v)) return *b ? 1.0 : 0.0;

            if (const auto *s = std::get_if<std::string>(&v)) {
                if (*s == "true") return 1.0;

                char *end = nullptr;
                const double parsed = parseDecimal(s->c_str(), &end);
                if (end != s->c_str() && *end == '\0') return parsed;
            }

            return 0.0;
        }

        bool truthy(const PropValue &v) {
            return numberOf(v) != 0.0;
        }

        uint32_t layerOf(const PropValue &v) {
            const double d = numberOf(v);
            if (!std::isfinite(d) || d < 1.0) return 0;

            constexpr double kMax = double(std::numeric_limits<uint32_t>::max());

            return uint32_t(std::min(std::trunc(d), kMax));
        }

        void collect(PrimitiveNode *node, std::vector<PrimitiveNode *> &out) {
            if (!node) return;

            if (inTopLayer(*node)) out.push_back(node);

            for (PrimitiveNode *child: node->children) collect(child, out);
        }

        const PrimitiveNode *layerRootOf(const PrimitiveNode *node) {
            for (const PrimitiveNode *n = node; n; n = n->parent) {
                if (inTopLayer(*n)) return n;
            }

            return nullptr;
        }
    }

    bool applyTopLayerKey(PrimitiveNode &node, std::string_view key, const PropValue &v) {
        if (key == kTopLayerKey) {
            node.topLayer = layerOf(v);

            return true;
        }

        if (key == kModalKey) {
            node.topLayerModal = truthy(v);

            return true;
        }

        return false;
    }

    std::vector<PrimitiveNode *> topLayerNodes(PrimitiveNode *root) {
        std::vector<PrimitiveNode *> out;
        if (!root || !mayHoldTopLayerNodes(*root)) return out;

        collect(root, out);
        std::stable_sort(out.begin(), out.end(),
                         [](const PrimitiveNode *a, const PrimitiveNode *b) { return a->topLayer < b->topLayer; });

        return out;
    }

    PrimitiveNode *topmostModal(const std::vector<PrimitiveNode *> &layers) {
        const auto modal = std::find_if(layers.rbegin(), layers.rend(),
                                        [](const PrimitiveNode *layer) { return layer->topLayerModal; });

        return modal != layers.rend() ? *modal : nullptr;
    }

    bool FocusScope::contains(const PrimitiveNode *node) const {
        if (!modal) return true;

        for (const PrimitiveNode *layer = layerRootOf(node); layer; layer = layerRootOf(layer->parent)) {
            if (layer == modal || layer->topLayer > modal->topLayer) return true;
        }

        return false;
    }

    FocusScope focusScopeOf(PrimitiveNode *root) {
        return FocusScope{topmostModal(topLayerNodes(root))};
    }

    void TopLayerQueue::beginFrame() {
        pending_.clear();
    }

    void TopLayerQueue::defer(PrimitiveNode *node, float offsetX, float offsetY) {
        pending_.push_back(Entry{node, offsetX, offsetY});
    }

    void TopLayerQueue::deferWithin(const PrimitiveNode &parent, float offsetX, float offsetY) {
        if (!mayHoldTopLayerNodes(parent)) return;

        if (keepsScrollOffset(&parent)) {
            offsetX += parent.layout.scrollX;
            offsetY += parent.layout.scrollY;
        }

        for (PrimitiveNode *child: parent.children) {
            if (!child) continue;

            if (inTopLayer(*child)) defer(child, offsetX, offsetY);
            else deferWithin(*child, offsetX, offsetY);
        }
    }

    std::optional<TopLayerQueue::Entry> TopLayerQueue::popLowest() {
        if (pending_.empty()) return std::nullopt;

        const auto lowest = std::min_element(pending_.begin(), pending_.end(), [](const Entry &a, const Entry &b) {
            return a.node->topLayer < b.node->topLayer;
        });
        const Entry entry = *lowest;
        pending_.erase(lowest);

        return entry;
    }
}
