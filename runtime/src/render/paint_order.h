#ifndef CREACT_RENDER_PAINT_ORDER_H
#define CREACT_RENDER_PAINT_ORDER_H

#include "render/primitive_node.h"
#include "render/top_layer.h"

#include <algorithm>
#include <cstdint>
#include <limits>
#include <vector>

namespace creact {
    inline bool positioned(const PrimitiveNode &n) {
        return n.layoutSpec.position != PositionMode::Static;
    }

    inline int64_t paintOrderKey(const PrimitiveNode *n) {
        if (!n) return 0;

        return int64_t(n->paint.zIndex) * 2 + (n->paint.zIndex == 0 && positioned(*n) ? 1 : 0);
    }

    inline bool paintsBefore(const PrimitiveNode *a, const PrimitiveNode *b) {
        return paintOrderKey(a) < paintOrderKey(b);
    }

    inline bool boxless(const PrimitiveNode *n) {
        return n && n->layoutSpec.display == DisplayMode::Contents && !inTopLayer(*n) && !n->children.empty();
    }

    inline bool inPaintOrder(const std::vector<PrimitiveNode *> &children) {
        return std::is_sorted(children.begin(), children.end(), paintsBefore);
    }

    inline bool anyBoxless(const std::vector<PrimitiveNode *> &children) {
        return std::any_of(children.begin(), children.end(), boxless);
    }

    struct ChildOrder {
        bool flatten = false;
        bool sorted = true;
    };

    inline ChildOrder childOrderOf(const std::vector<PrimitiveNode *> &children) {
        ChildOrder order;
        int64_t previous = std::numeric_limits<int64_t>::min();
        for (const PrimitiveNode *child: children) {
            const int64_t key = paintOrderKey(child);
            order.flatten = order.flatten || boxless(child);
            order.sorted = order.sorted && key >= previous;
            previous = key;
        }

        return order;
    }

    inline void appendFlattened(const std::vector<PrimitiveNode *> &children, std::vector<PrimitiveNode *> &out) {
        for (PrimitiveNode *c: children) {
            if (boxless(c)) appendFlattened(c->children, out);
            else out.push_back(c);
        }
    }

    inline void sortedPaintOrder(const std::vector<PrimitiveNode *> &children, std::vector<PrimitiveNode *> &out) {
        out.clear();
        appendFlattened(children, out);
        std::stable_sort(out.begin(), out.end(), paintsBefore);
    }
}

#endif
