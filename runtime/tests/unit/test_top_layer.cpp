#include <doctest/doctest.h>

#include "key_consumer.h"
#include "layout_fixture.h"
#include "top_layer_fixture.h"

#include "render/top_layer.h"

#include <cmath>
#include <cstdint>
#include <limits>
#include <string>
#include <vector>

namespace creact::test {
    namespace {
        uint32_t layerAfter(PrimitiveNode *n, const PropValue &v) {
            applyTopLayerKey(*n, "__crTopLayer", v);

            return n->topLayer;
        }

        bool modalAfter(PrimitiveNode *n, const PropValue &v) {
            applyTopLayerKey(*n, "__crModal", v);

            return n->topLayerModal;
        }
    }

    TEST_CASE("top layer: the props reach the node and clearing them returns it to the tree") {
        LayoutTree t;
        PrimitiveNode *dialog = t.add(t.root, R"({"width":100,"height":50,"__crTopLayer":3,"__crModal":true})");
        CHECK(dialog->topLayer == 3u);
        CHECK(dialog->topLayerModal);

        t.props(dialog, R"({"__crTopLayer":null,"__crModal":null})");
        CHECK(dialog->topLayer == 0u);
        CHECK_FALSE(dialog->topLayerModal);

        t.props(dialog, R"({"__crTopLayer":0})");
        CHECK(dialog->topLayer == 0u);

        CHECK(nativeConsumerOf("__crTopLayer") == KeyConsumer::NodeAttribute);
        CHECK(nativeConsumerOf("__crModal") == KeyConsumer::NodeAttribute);
    }

    TEST_CASE("top layer: __crTopLayer takes the whole part of numbers from 1 up") {
        TopLayerTree t;
        PrimitiveNode *n = t.make(t.root, 0, 0, 10, 10);
        CHECK(layerAfter(n, PropValue{2.9}) == 2u);
        CHECK(layerAfter(n, PropValue{std::string("3")}) == 3u);
        CHECK(layerAfter(n, PropValue{true}) == 1u);
        CHECK(layerAfter(n, PropValue{0.5}) == 0u);
        CHECK(layerAfter(n, PropValue{-1.0}) == 0u);
        CHECK(layerAfter(n, PropValue{std::nan("")}) == 0u);
        CHECK(layerAfter(n, PropValue{std::string("abc")}) == 0u);
        CHECK(layerAfter(n, PropValue{1e20}) == std::numeric_limits<uint32_t>::max());
        CHECK(layerAfter(n, PropValue{}) == 0u);
    }

    TEST_CASE("top layer: __crModal is true for \"true\" and non-zero numbers") {
        TopLayerTree t;
        PrimitiveNode *n = t.make(t.root, 0, 0, 10, 10);
        CHECK(modalAfter(n, PropValue{std::string("true")}));
        CHECK(modalAfter(n, PropValue{1.0}));
        CHECK_FALSE(modalAfter(n, PropValue{0.0}));
    }

    TEST_CASE("top layer: other underscore keys are not consumed and leave the node alone") {
        TopLayerTree t;
        PrimitiveNode *n = t.make(t.root, 0, 0, 10, 10);
        CHECK_FALSE(applyTopLayerKey(*n, "__crOther", PropValue{1.0}));
        CHECK(n->topLayer == 0u);
        CHECK_FALSE(n->topLayerModal);
    }

    TEST_CASE("top layer: no nodes are listed after the last one is demoted or destroyed") {
        TopLayerTree t;
        PrimitiveNode *a = t.box(t.root, 0.1f, 0, 0, 10, 10);
        PrimitiveNode *b = t.box(t.root, 0.2f, 0, 0, 10, 10);
        promote(a, 2);
        promote(b, 1);
        CHECK(topLayerNodes(t.root) == std::vector<PrimitiveNode *>{b, a});

        demote(a);
        CHECK(topLayerNodes(t.root) == std::vector<PrimitiveNode *>{b});

        t.destroy(b);
        CHECK(topLayerNodes(t.root).empty());
    }

    TEST_CASE("top layer: a node promoted while detached paints once attached under a skipped ancestor") {
        TopLayerTree t;
        PrimitiveNode *tl = t.box(nullptr, 0.1f, 10, 10, 20, 20);
        promote(tl, 1);

        DrawList list;
        drawTree(list, t.root);
        drawTree(list, t.root);

        PrimitiveNode *hidden = t.box(t.root, 0.5f, 0, 0, 100, 100);
        hidden->paint.opacity = 0.0f;
        t.attach(hidden, tl);
        drawTree(list, t.root);
        CHECK(boxByRed(list, 0.1f) >= 0);
    }

    TEST_CASE("top layer: the queue hands out the lowest layer first and equal layers in defer order") {
        TopLayerTree t;
        PrimitiveNode *a = t.make(t.root, 0, 0, 10, 10);
        PrimitiveNode *b = t.make(t.root, 0, 0, 10, 10);
        PrimitiveNode *c = t.make(t.root, 0, 0, 10, 10);
        promote(a, 2);
        promote(b, 1);
        promote(c, 2);

        TopLayerQueue queue;
        queue.beginFrame();
        queue.defer(a, 0.0f, 0.0f);
        queue.defer(b, 0.0f, 0.0f);
        queue.defer(c, 0.0f, 0.0f);

        std::vector<PrimitiveNode *> order;
        while (const auto entry = queue.popLowest()) order.push_back(entry->node);
        CHECK(order == std::vector<PrimitiveNode *>{b, a, c});
    }
}
