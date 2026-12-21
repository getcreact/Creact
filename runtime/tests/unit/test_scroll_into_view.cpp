#include "scroller_builders.h"

#include "input/router/keyboard_scroll.h"

#include <doctest/doctest.h>

namespace creact::test {
    TEST_CASE("scroll into view: a visible node stays, others scroll just enough to meet the nearest edge") {
        LayoutTree t;
        auto *s = t.add(t.root, kScroller);
        const auto rows = addChildren(t, s, kRow, 10);
        t.settle();

        CHECK_FALSE(scrollIntoViewNearest(rows[0]));
        CHECK(s->layout.scrollY == 0.0f);

        CHECK(scrollIntoViewNearest(rows[3]));
        CHECK(s->layout.scrollY == doctest::Approx(100.0f));

        CHECK(scrollIntoViewNearest(rows[0]));
        CHECK(s->layout.scrollY == doctest::Approx(0.0f));
    }

    TEST_CASE("scroll into view: a node longer than the view moves the edge that needs the smaller move") {
        LayoutTree t;
        auto *s = t.add(t.root, kScroller);
        auto *tall = t.add(s, R"({"height":140,"flexShrink":0})");
        auto *taller = t.add(s, R"({"height":300,"flexShrink":0})");
        addChildren(t, s, kRow, 4);
        t.settle();

        s->layout.scrollY = 50.0f;
        CHECK(scrollIntoViewNearest(tall));
        CHECK(s->layout.scrollY == doctest::Approx(40.0f));

        s->layout.scrollY = 190.0f;
        CHECK_FALSE(scrollIntoViewNearest(taller));
        CHECK(s->layout.scrollY == doctest::Approx(190.0f));
    }

    TEST_CASE("scroll into view: the horizontal axis and borders count") {
        LayoutTree t;
        auto *row = t.add(t.root, kRowScroller);
        const auto columns = addChildren(t, row, kColumn, 3);
        auto *bordered = t.add(
            t.root, R"({"width":200,"height":100,"boxSizing":"border-box","overflow":"scroll","borderWidth":10})");
        const auto rows = addChildren(t, bordered, kRow, 6);
        t.settle();

        CHECK(scrollIntoViewNearest(columns[2]));
        CHECK(row->layout.scrollX == doctest::Approx(250.0f));
        CHECK(row->layout.scrollY == 0.0f);

        CHECK(scrollIntoViewNearest(rows[1]));
        CHECK(bordered->layout.scrollY == doctest::Approx(20.0f));
    }

    TEST_CASE("scroll into view: nested scrollers both move, the outer one past the inner offset") {
        LayoutTree t;
        auto *outer = t.add(t.root, kScroller);
        t.add(outer, R"({"height":100,"flexShrink":0})");
        auto *inner = t.add(outer, R"({"height":100,"flexShrink":0,"overflow":"scroll"})");
        const auto innerRows = addChildren(t, inner, kRow, 5);
        t.add(outer, R"({"height":300,"flexShrink":0})");
        t.settle();

        CHECK(scrollIntoViewNearest(innerRows[3]));
        CHECK(inner->layout.scrollY == doctest::Approx(100.0f));
        CHECK(outer->layout.scrollY == doctest::Approx(100.0f));
    }

    TEST_CASE("scroll into view: a hidden axis, a zero-size node and null do not scroll") {
        LayoutTree t;
        auto *s = t.add(t.root, R"({"width":200,"height":100,"overflow":"scroll","overflowY":"hidden"})");
        const auto rows = addChildren(t, s, kRow, 6);
        auto *empty = t.add(s, R"({"height":0,"flexShrink":0})");
        t.settle();

        CHECK_FALSE(scrollIntoViewNearest(rows[5]));
        CHECK(s->layout.scrollY == 0.0f);
        CHECK_FALSE(scrollIntoViewNearest(empty));
        CHECK_FALSE(scrollIntoViewNearest(nullptr));
    }
}
