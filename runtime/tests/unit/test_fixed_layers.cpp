#include <doctest/doctest.h>

#include "render/backend/draw/fixed_layers.h"
#include "render/primitive_node.h"

#include <optional>

namespace creact::test {
    namespace {
        void adopt(PrimitiveNode &parent, PrimitiveNode &child) {
            child.parent = &parent;
            parent.children.push_back(&child);
        }

        FixedFrame frameOf(const PrimitiveNode &node, float offsetX) {
            FixedFrame frame;
            frame.node = &node;
            frame.offset = DrawOffset{offsetX, 0.0f};

            return frame;
        }
    }

    TEST_CASE("fixed layers: a fixed node uses the frame of its containing block, else the root frame") {
        PrimitiveNode root;
        PrimitiveNode contained;
        PrimitiveNode inner;
        PrimitiveNode fixedInContained;
        PrimitiveNode fixedAtRoot;
        contained.layoutSpec.containLayout = true;
        fixedInContained.layoutSpec.position = PositionMode::Fixed;
        fixedAtRoot.layoutSpec.position = PositionMode::Fixed;
        adopt(root, contained);
        adopt(contained, inner);
        adopt(inner, fixedInContained);
        adopt(root, fixedAtRoot);

        FixedLayers layers;
        layers.beginFrame(&root);
        layers.beginPass(AffineBounds{0.0f, 0.0f, 100.0f, 100.0f});
        CHECK(layers.opensFrame(contained));
        CHECK_FALSE(layers.opensFrame(root));
        CHECK_FALSE(layers.opensFrame(inner));
        layers.pushFrame(frameOf(contained, 7.0f));

        const FixedFrame *inContained = layers.frameFor(&fixedInContained);
        REQUIRE(inContained);
        CHECK(inContained->node == &contained);
        CHECK(inContained->offset.x == doctest::Approx(7.0f));

        const FixedFrame *atRoot = layers.frameFor(&fixedAtRoot);
        REQUIRE(atRoot);
        CHECK(atRoot->node == &root);
        CHECK(atRoot->visible.x1 == doctest::Approx(100.0f));

        CHECK_FALSE(layers.frameFor(&inner));
        const FixedFrame *innermost = layers.frameOrInnermost(&inner);
        REQUIRE(innermost);
        CHECK(innermost->node == &contained);

        layers.popFrame();
        CHECK(layers.frameFor(&fixedInContained) == nullptr);
        const FixedFrame *afterPop = layers.frameOrInnermost(&fixedInContained);
        REQUIRE(afterPop);
        CHECK(afterPop->node == &root);
    }

    TEST_CASE("fixed layers: without a root no frame is found") {
        PrimitiveNode parent;
        PrimitiveNode fixed;
        fixed.layoutSpec.position = PositionMode::Fixed;
        adopt(parent, fixed);

        FixedLayers layers;
        layers.beginFrame(nullptr);
        layers.beginPass(AffineBounds{});
        CHECK(layers.frameOrInnermost(&fixed) == nullptr);
    }

    TEST_CASE("fixed layers: a top layer node is deferred until it becomes the root of its own pass") {
        PrimitiveNode root;
        PrimitiveNode dialog;
        dialog.topLayer = 1;
        adopt(root, dialog);

        FixedLayers layers;
        layers.beginFrame(&root);
        CHECK_FALSE(layers.defersToTopLayer(root));
        REQUIRE(layers.defersToTopLayer(dialog));
        layers.deferToTopLayer(&dialog, DrawOffset{3.0f, 4.0f});

        const std::optional<TopLayerQueue::Entry> entry = layers.nextTopLayer();
        REQUIRE(entry);
        CHECK(entry->node == &dialog);
        CHECK(entry->offsetX == doctest::Approx(3.0f));
        CHECK(entry->offsetY == doctest::Approx(4.0f));
        CHECK_FALSE(layers.defersToTopLayer(dialog));

        CHECK_FALSE(layers.nextTopLayer());
        CHECK(layers.defersToTopLayer(dialog));
    }
}
