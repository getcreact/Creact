#include "layout/yoga/overflow_resolve.h"

#include <doctest/doctest.h>
#include <yoga/Yoga.h>

#include <memory>

namespace creact::test {
    namespace {
        struct OverflowNode {
            std::unique_ptr<YGNode, decltype(&YGNodeFree)> yoga{YGNodeNew(), &YGNodeFree};
            PrimitiveNode node;

            OverflowNode() { node.yoga = yoga.get(); }

            void resolve() { resolveOverflow(&node); }

            YGOverflow yogaOverflow() const { return YGNodeStyleGetOverflow(yoga.get()); }
        };
    }

    TEST_CASE("overflow resolve: an unstyled box overflows visibly") {
        OverflowNode o;
        o.resolve();

        CHECK(o.node.overflowX == OverflowMode::Visible);
        CHECK(o.node.overflowY == OverflowMode::Visible);
        CHECK(o.node.overflow == OverflowMode::Visible);
        CHECK(o.yogaOverflow() == YGOverflowVisible);
    }

    TEST_CASE("overflow resolve: the axis longhands win over the overflow shorthand") {
        OverflowNode o;
        o.node.overflowSpec.both = OverflowMode::Hidden;
        o.node.overflowSpec.y = OverflowMode::Scroll;
        o.resolve();

        CHECK(o.node.overflowX == OverflowMode::Hidden);
        CHECK(o.node.overflowY == OverflowMode::Scroll);
        CHECK(o.node.overflow == OverflowMode::Scroll);
        CHECK(o.yogaOverflow() == YGOverflowScroll);
    }

    TEST_CASE("overflow resolve: beside a scroll container axis a visible axis scrolls and a clipped axis hides") {
        OverflowNode o;
        o.node.overflowSpec.x = OverflowMode::Hidden;
        o.resolve();
        CHECK(o.node.overflowY == OverflowMode::Scroll);

        o.node.overflowSpec.y = OverflowMode::Clip;
        o.resolve();
        CHECK(o.node.overflowY == OverflowMode::Hidden);
        CHECK(o.node.overflow == OverflowMode::Hidden);
        CHECK(o.yogaOverflow() == YGOverflowHidden);
    }

    TEST_CASE("overflow resolve: paint containment clips visible axes without making a scroll container") {
        OverflowNode o;
        o.node.layoutSpec.containPaint = true;
        o.resolve();

        CHECK(o.node.overflowX == OverflowMode::Clip);
        CHECK(o.node.overflowY == OverflowMode::Clip);
        CHECK(o.node.overflow == OverflowMode::Clip);
        CHECK(o.yogaOverflow() == YGOverflowVisible);
    }

    TEST_CASE("overflow resolve: display contents never clips or scrolls") {
        OverflowNode o;
        o.node.overflowSpec.both = OverflowMode::Scroll;
        o.node.layoutSpec.display = DisplayMode::Contents;
        o.resolve();

        CHECK(o.node.overflow == OverflowMode::Visible);
        CHECK(o.yogaOverflow() == YGOverflowVisible);
    }
}
