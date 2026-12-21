#include <doctest/doctest.h>

#include "layout_fixture.h"
#include "scroller_builders.h"

#include "layout/yoga/layout_warn.h"

namespace creact::test {
    TEST_CASE("overflow axes: the shorthand sets both axes, like CSS") {
        LayoutTree t;
        PrimitiveNode *s = t.add(t.root, R"({"overflow":"scroll"})");

        CHECK(s->overflowX == OverflowMode::Scroll);
        CHECK(s->overflowY == OverflowMode::Scroll);
        CHECK(s->overflow == OverflowMode::Scroll);

        t.props(s, R"({"overflow":"hidden"})");
        CHECK(s->overflowX == OverflowMode::Hidden);
        CHECK(s->overflowY == OverflowMode::Hidden);
        CHECK(s->overflow == OverflowMode::Hidden);
    }

    TEST_CASE("overflow axes: clip clips without scrolling, and one axis may clip alone") {
        LayoutTree t;
        const PrimitiveNode *both = t.add(t.root, R"({"overflow":"clip"})");
        const PrimitiveNode *xOnly = t.add(t.root, R"({"overflowX":"clip","overflowY":"visible"})");
        const PrimitiveNode *beside = t.add(t.root, R"({"overflowX":"clip","overflowY":"auto"})");

        CHECK(both->overflowX == OverflowMode::Clip);
        CHECK(both->overflowY == OverflowMode::Clip);
        CHECK(both->overflow == OverflowMode::Clip);
        CHECK(xOnly->overflowX == OverflowMode::Clip);
        CHECK(xOnly->overflowY == OverflowMode::Visible);
        CHECK(xOnly->overflow == OverflowMode::Clip);
        CHECK(beside->overflowX == OverflowMode::Hidden);
        CHECK(beside->overflowY == OverflowMode::Scroll);
        CHECK(beside->overflow == OverflowMode::Scroll);
    }

    TEST_CASE("overflow axes: overlay means auto, and an unknown value warns and stays visible") {
        LayoutTree t;
        const PrimitiveNode *overlay = t.add(t.root, R"({"overflow":"overlay"})");
        CHECK(overlay->overflow == OverflowMode::Scroll);

        resetLayoutWarnings();
        const PrimitiveNode *bogus = t.add(t.root, R"({"overflow":"sideways"})");
        CHECK(bogus->overflow == OverflowMode::Visible);
        CHECK(layoutWarningCount() == 1);
    }

    TEST_CASE("overflow axes: longhands after the scroll shorthand pick the axes, auto meaning scroll") {
        LayoutTree t;
        const PrimitiveNode *row = t.add(t.root, R"({"overflow":"scroll","overflowX":"auto","overflowY":"hidden"})");
        const PrimitiveNode *column = t.add(t.root, R"({"overflow":"scroll","overflowX":"hidden","overflowY":"auto"})");

        CHECK(row->overflowX == OverflowMode::Scroll);
        CHECK(row->overflowY == OverflowMode::Hidden);
        CHECK(row->overflow == OverflowMode::Scroll);
        CHECK(column->overflowX == OverflowMode::Hidden);
        CHECK(column->overflowY == OverflowMode::Scroll);
        CHECK(column->overflow == OverflowMode::Scroll);
    }

    TEST_CASE("overflow axes: a longhand wins whichever order the keys arrive in") {
        LayoutTree t;
        PrimitiveNode *s = t.add(t.root, R"({"overflowY":"hidden"})");
        t.props(s, R"({"overflow":"scroll"})");

        CHECK(s->overflowX == OverflowMode::Scroll);
        CHECK(s->overflowY == OverflowMode::Hidden);

        t.props(s, R"({"overflowY":null})");
        CHECK(s->overflowY == OverflowMode::Scroll);

        t.props(s, R"({"overflow":null})");
        CHECK(s->overflow == OverflowMode::Visible);
    }

    TEST_CASE("overflow axes: visible beside a clipping axis computes to auto") {
        LayoutTree t;
        PrimitiveNode *s = t.add(t.root, R"({"overflowY":"auto"})");

        CHECK(s->overflowX == OverflowMode::Scroll);
        CHECK(s->overflowY == OverflowMode::Scroll);

        t.props(s, R"({"overflowY":null,"overflowX":"hidden"})");
        CHECK(s->overflowX == OverflowMode::Hidden);
        CHECK(s->overflowY == OverflowMode::Scroll);
    }

    TEST_CASE("overflow axes: clearing both longhands stops the node being a scroll container") {
        LayoutTree t;
        PrimitiveNode *s = t.add(
            t.root,
            R"({"width":200,"height":100,"display":"flex","flexDirection":"row","overflowX":"auto","overflowY":"hidden"})");
        addChildren(t, s, kColumn, 3);
        t.settle();
        s->layout.scrollVelocityX = 600.0f;
        CHECK(t.layout.tickScrollMomentum(1.0f / 60.0f));

        t.props(s, R"({"overflowX":null,"overflowY":null})");
        t.settle();
        CHECK(s->overflow == OverflowMode::Visible);
        CHECK(s->layout.scrollX == 0.0f);
        CHECK_FALSE(t.layout.tickScrollMomentum(1.0f / 60.0f));
    }
}
