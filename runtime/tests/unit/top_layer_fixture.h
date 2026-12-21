#ifndef CREACT_TESTS_UNIT_TOP_LAYER_FIXTURE_H
#define CREACT_TESTS_UNIT_TOP_LAYER_FIXTURE_H

#include <doctest/doctest.h>

#include "text_draw_fixtures.h"

#include "render/backend/draw/draw_list.h"
#include "render/primitive_node.h"
#include "render/top_layer.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

namespace creact::test {
    struct TopLayerTree {
        std::vector<std::unique_ptr<creact::PrimitiveNode>> nodes;
        creact::PrimitiveNode *root = nullptr;

        TopLayerTree() { root = make(nullptr, 0, 0, 400, 300); }

        creact::PrimitiveNode *make(creact::PrimitiveNode *parent, float x, float y, float w, float h,
                                    creact::PrimitiveType type = creact::PrimitiveType::Box) {
            nodes.push_back(std::make_unique<creact::PrimitiveNode>());
            creact::PrimitiveNode *n = nodes.back().get();
            n->type = type;
            n->layout.x = x;
            n->layout.y = y;
            n->layout.w = w;
            n->layout.h = h;
            if (parent) attach(parent, n);

            return n;
        }

        void attach(creact::PrimitiveNode *parent, creact::PrimitiveNode *n) {
            n->parent = parent;
            parent->children.push_back(n);
        }

        creact::PrimitiveNode *box(creact::PrimitiveNode *parent, float red, float x, float y, float w, float h) {
            creact::PrimitiveNode *n = make(parent, x, y, w, h);
            n->paint.background = {red, 0.0f, 0.0f, 1.0f};

            return n;
        }

        creact::PrimitiveNode *field(creact::PrimitiveNode *parent, float x, float y) {
            return make(parent, x, y, 100, 20, creact::PrimitiveType::TextInput);
        }

        void destroy(creact::PrimitiveNode *n) {
            auto &sibs = n->parent->children;
            sibs.erase(std::remove(sibs.begin(), sibs.end(), n), sibs.end());
            std::vector<creact::PrimitiveNode *> doomed{n};
            for (size_t i = 0; i < doomed.size(); ++i) {
                for (creact::PrimitiveNode *c: doomed[i]->children) doomed.push_back(c);
            }

            for (creact::PrimitiveNode *d: doomed) {
                const auto owns = [d](const std::unique_ptr<creact::PrimitiveNode> &p) { return p.get() == d; };
                nodes.erase(std::remove_if(nodes.begin(), nodes.end(), owns), nodes.end());
            }
        }
    };

    inline void promote(creact::PrimitiveNode *n, double layer, bool modal = false) {
        creact::applyTopLayerKey(*n, "__crTopLayer", creact::PropValue{layer});
        creact::applyTopLayerKey(*n, "__crModal", creact::PropValue{modal});
    }

    inline void demote(creact::PrimitiveNode *n) {
        creact::applyTopLayerKey(*n, "__crTopLayer", creact::PropValue{});
        creact::applyTopLayerKey(*n, "__crModal", creact::PropValue{});
    }

    inline int boxByRed(const creact::DrawList &list, float red) {
        const auto &boxes = list.boxes();
        for (size_t i = 0; i < boxes.size(); ++i) {
            if (boxes[i].fillA > 0.0f && boxes[i].fillR / boxes[i].fillA == doctest::Approx(red)) return int(i);
        }

        return -1;
    }

    inline int clipDepthOf(const creact::DrawList &list, int index) {
        int depth = 0;
        for (const creact::DrawCmd &c: list.commands()) {
            if (c.kind == creact::DrawKind::BeginClip) ++depth;
            else if (c.kind == creact::DrawKind::EndClip) --depth;
            else if (c.kind == creact::DrawKind::Box && size_t(index) >= c.instanceFirst &&
                     size_t(index) < c.instanceFirst + c.instanceCount) {
                return depth;
            }
        }

        return -1;
    }

    inline void drawTree(creact::DrawList &list, creact::PrimitiveNode *root) {
        list.build(root, nullResolver, nullptr, 1.0f);
    }
}

#endif
