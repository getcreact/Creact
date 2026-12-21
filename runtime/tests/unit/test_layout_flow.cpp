#include "flow_fixture.h"
#include "layout/yoga/flow.h"

#include <doctest/doctest.h>
#include <yoga/Yoga.h>

namespace creact::test {
    TEST_CASE("layout flow: a block stacks its children unless every in-flow child is inline level") {
        FlowTree t;
        PrimitiveNode *box = t.add(t.root, DisplayMode::Block);
        CHECK(isStack(box));

        PrimitiveNode *a = t.add(box, DisplayMode::InlineBlock);
        t.add(box, DisplayMode::Inline);
        CHECK(isInlineRow(box));

        PrimitiveNode *block = t.add(box, DisplayMode::Block);
        CHECK(isStack(box));
        CHECK(YGNodeStyleGetAlignSelf(a->yoga) == YGAlignFlexStart);

        t.remove(block);
        CHECK(isInlineRow(box));
        CHECK(YGNodeStyleGetAlignSelf(a->yoga) == YGAlignAuto);
    }

    TEST_CASE("layout flow: removing inline children keeps the run until the last in-flow one is gone") {
        FlowTree t;
        PrimitiveNode *box = t.add(t.root, DisplayMode::Block);
        PrimitiveNode *first = t.add(box, DisplayMode::Inline);
        PrimitiveNode *second = t.add(box, DisplayMode::Inline);
        PrimitiveNode *hidden = t.add(box, DisplayMode::None);
        REQUIRE(isInlineRow(box));

        t.remove(first);
        CHECK(isInlineRow(box));

        t.remove(second);
        CHECK(isStack(box));

        t.remove(hidden);
        CHECK(isStack(box));
    }

    TEST_CASE("layout flow: removing one of two block children keeps the stack without resolving the container again") {
        FlowTree t;
        PrimitiveNode *box = t.add(t.root, DisplayMode::Block);
        t.add(box, DisplayMode::Inline);
        PrimitiveNode *first = t.add(box, DisplayMode::Block);
        PrimitiveNode *second = t.add(box, DisplayMode::Block);
        REQUIRE(isStack(box));
        YGNodeStyleSetJustifyContent(box->yoga, YGJustifySpaceBetween);

        t.remove(first);
        CHECK(YGNodeStyleGetJustifyContent(box->yoga) == YGJustifySpaceBetween);

        t.remove(second);
        CHECK(isInlineRow(box));
    }

    TEST_CASE("layout flow: a block child leaving the flow lets its inline siblings run inline") {
        FlowTree t;
        PrimitiveNode *box = t.add(t.root, DisplayMode::Block);
        t.add(box, DisplayMode::Inline);
        PrimitiveNode *block = t.add(box, DisplayMode::Block);
        REQUIRE(isStack(box));

        SUBCASE("display: none") {
            t.setDisplay(block, DisplayMode::None);
            CHECK(isInlineRow(box));
        }

        SUBCASE("position: absolute") {
            t.setPosition(block, PositionMode::Absolute);
            CHECK(isInlineRow(box));

            t.setPosition(block, PositionMode::Static);
            CHECK(isStack(box));
        }

        SUBCASE("turning inline itself") {
            t.setDisplay(block, DisplayMode::InlineBlock);
            CHECK(isInlineRow(box));
        }
    }

    TEST_CASE("layout flow: children of a display contents box count for the box that lays them out") {
        FlowTree t;
        PrimitiveNode *box = t.add(t.root, DisplayMode::Block);
        PrimitiveNode *wrapper = t.add(box, DisplayMode::Contents);
        t.add(wrapper, DisplayMode::Inline);
        CHECK(isInlineRow(box));
        CHECK(formattingParent(wrapper->children[0]) == box);

        t.add(wrapper, DisplayMode::Block);
        CHECK(isStack(box));
    }

    TEST_CASE("layout flow: an empty block or one with only out-of-flow children is a stack") {
        FlowTree t;
        PrimitiveNode *empty = t.add(t.root, DisplayMode::Block);
        CHECK(isStack(empty));

        PrimitiveNode *floating = t.add(empty, DisplayMode::Inline);
        t.setPosition(floating, PositionMode::Absolute);
        CHECK(isStack(empty));
    }
}
