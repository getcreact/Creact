#include "layout_fixture.h"
#include "motion_fixture.h"

#include "layout/fixed_position.h"

#include <doctest/doctest.h>
#include <yoga/Yoga.h>

namespace creact::test {
    TEST_CASE("layout features: out-of-flow nodes are counted as position changes and as nodes leave") {
        LayoutTree f;
        PrimitiveNode *a = f.add(f.root, R"({"position":"fixed"})");
        PrimitiveNode *b = f.add(f.root, R"({"position":"absolute"})");
        f.add(f.root, R"({"position":"relative"})");
        CHECK(f.layout.features().outOfFlowNodes == 2);

        f.props(a, R"({"position":"static"})");
        CHECK(f.layout.features().outOfFlowNodes == 1);

        f.layout.detach(b);
        CHECK(f.layout.features().outOfFlowNodes == 0);
    }

    TEST_CASE("layout features: fixed nodes are counted per layout, so another tree stays without them") {
        LayoutTree f;
        LayoutTree other;
        PrimitiveNode *a = f.add(f.root, R"({"position":"fixed"})");
        PrimitiveNode *b = f.add(f.root, R"({"position":"fixed"})");
        CHECK(f.layout.features().fixedNodes == 2);
        CHECK(other.layout.features().fixedNodes == 0);
        CHECK_FALSE(mayHoldFixedNodes(*other.root));

        f.props(a, R"({"position":"absolute"})");
        CHECK(f.layout.features().fixedNodes == 1);

        f.layout.detach(b);
        CHECK(f.layout.features().fixedNodes == 0);
        CHECK_FALSE(mayHoldFixedNodes(*f.root));
    }

    TEST_CASE("layout features: top layer nodes are counted as they are promoted and leave") {
        LayoutTree f;
        LayoutTree other;
        PrimitiveNode *dialog = f.add(f.root, R"({"__crTopLayer":1})");
        CHECK(f.layout.features().topLayerNodes == 1);
        CHECK(other.layout.features().topLayerNodes == 0);

        f.props(dialog, R"({"__crTopLayer":0})");
        CHECK(f.layout.features().topLayerNodes == 0);

        f.props(dialog, R"({"__crTopLayer":2})");
        f.layout.detach(dialog);
        CHECK(f.layout.features().topLayerNodes == 0);
    }

    TEST_CASE("layout features: mixed length slots are counted as they are set and cleared") {
        LayoutTree f;
        PrimitiveNode *box = f.add(f.root, R"J({"width":"calc(50% + 10px)","marginLeft":"calc(10% - 4px)"})J");
        CHECK(f.layout.features().mixedLengthSlots == 2);

        f.props(box, R"J({"width":40,"marginLeft":"calc(10% - 4px)"})J");
        CHECK(f.layout.features().mixedLengthSlots == 1);

        f.layout.detach(box);
        CHECK(f.layout.features().mixedLengthSlots == 0);
    }

    TEST_CASE("layout features: only attached mixed length nodes follow a viewport resize") {
        LayoutTree f;
        PrimitiveNode *kept = f.add(f.root, R"J({"width":"calc(50vw + 10px)","height":10})J");
        PrimitiveNode *dropped = f.add(f.root, R"J({"width":"calc(25vw - 2px)","height":10})J");
        f.settle(200.0f, 100.0f);
        REQUIRE(kept->layout.w == doctest::Approx(110.0f));

        f.layout.detach(dropped);
        f.settle(400.0f, 100.0f);

        CHECK(kept->layout.w == doctest::Approx(210.0f));
        CHECK(f.layout.features().mixedLengthSlots == 1);
    }

    TEST_CASE("layout features: a keyframe that changes position is counted while it plays") {
        MotionTree f;
        REQUIRE(f.loadKeyframes(R"json({
  "lift": [
    { "offset": 0, "props": { "position": "absolute" } },
    { "offset": 1, "props": { "position": "absolute" } }
  ]
})json"));
        f.add(f.root, R"({"width":10,"height":10,"animation":"lift 100ms linear"})");
        f.tick(50.0);
        CHECK(f.layout.features().outOfFlowNodes == 1);

        f.tick(200.0);
        CHECK(f.layout.features().outOfFlowNodes == 0);
    }

    TEST_CASE("layout features: without out-of-flow nodes calculate leaves the yoga tree as the tree built it") {
        LayoutTree f;
        PrimitiveNode *outer = f.add(f.root, R"({"width":100,"height":100})");
        PrimitiveNode *inner = f.add(outer, R"({"width":10,"height":10})");
        f.settle();
        YGNodeRemoveChild(outer->yoga, inner->yoga);
        YGNodeInsertChild(f.root->yoga, inner->yoga, YGNodeGetChildCount(f.root->yoga));

        f.settle();

        CHECK(YGNodeGetParent(inner->yoga) == f.root->yoga);
    }

    TEST_CASE("layout features: a fixed node that turns static goes back under its parent") {
        LayoutTree f;
        PrimitiveNode *outer = f.add(f.root, R"({"width":100,"height":100,"marginTop":20})");
        PrimitiveNode *fixed = f.add(outer, R"({"position":"fixed","width":10,"height":10})");
        f.settle();
        REQUIRE(YGNodeGetParent(fixed->yoga) == f.root->yoga);

        f.props(fixed, R"({"position":"static","width":10,"height":10})");
        f.settle();

        CHECK(YGNodeGetParent(fixed->yoga) == outer->yoga);
        CHECK(fixed->layout.y == doctest::Approx(20.0f));
    }
}
