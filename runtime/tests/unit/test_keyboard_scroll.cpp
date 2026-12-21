#include "scroller_builders.h"

#include "input/router/keyboard_scroll.h"
#include "layout/scroll_extent.h"
#include "layout/scroll_physics.h"

#include "creact/creact_event.h"

#include <doctest/doctest.h>

#include <cstdint>

namespace creact::test {
    namespace {
        bool press(LayoutTree &t, PrimitiveNode *start, const char *key, uint16_t modifiers = 0) {
            return keyboardScroll(t.root, start, key, modifiers, scrollPhysicsFor(nullptr));
        }
    }

    TEST_CASE("keyboard scroll: arrows move 40px on their axis, command modifiers and other keys do nothing") {
        LayoutTree t;
        auto *row = t.add(t.root, kRowScroller);
        const auto columns = addChildren(t, row, kColumn, 3);
        t.settle();

        CHECK(press(t, columns[0], "ArrowRight"));
        CHECK(scrollDestinationX(row) == doctest::Approx(40.0f));
        CHECK(press(t, columns[0], "ArrowLeft"));
        CHECK(scrollDestinationX(row) == doctest::Approx(0.0f));

        CHECK_FALSE(press(t, columns[0], "ArrowRight", CREACT_KMOD_CTRL));
        CHECK_FALSE(press(t, columns[0], "ArrowRight", CREACT_KMOD_ALT));
        CHECK_FALSE(press(t, columns[0], "ArrowRight", CREACT_KMOD_META));
        CHECK_FALSE(press(t, columns[0], "a"));
        CHECK(scrollDestinationX(row) == doctest::Approx(0.0f));
    }

    TEST_CASE("keyboard scroll: a page is at least one arrow step") {
        LayoutTree t;
        auto *s = t.add(t.root, R"({"width":200,"height":20,"overflow":"scroll"})");
        const auto rows = addChildren(t, s, kRow, 4);
        t.settle();

        CHECK(press(t, rows[0], "PageDown"));
        CHECK(scrollDestinationY(s) == doctest::Approx(40.0f));
    }

    TEST_CASE("keyboard scroll: at its end the key chains to the ancestor, and nobody moving returns false") {
        LayoutTree t;
        auto *outer = t.add(t.root, kScroller);
        auto *inner = t.add(outer, R"({"height":100,"flexShrink":0,"overflow":"scroll"})");
        const auto innerRows = addChildren(t, inner, kRow, 4);
        t.add(outer, R"({"height":100,"flexShrink":0})");
        t.settle();
        inner->layout.scrollY = maxScrollY(inner);

        CHECK(press(t, innerRows[3], "ArrowDown"));
        CHECK(scrollDestinationY(outer) == doctest::Approx(40.0f));

        stopScrollMotion(outer);
        outer->layout.scrollY = maxScrollY(outer);
        CHECK_FALSE(press(t, innerRows[3], "ArrowDown"));
    }

    TEST_CASE("keyboard scroll: without a scroller around the start the first rendered scroller under the root moves") {
        LayoutTree t;
        auto *outside = t.add(t.root, R"({"height":20})");
        auto *hidden = t.add(t.root, R"({"width":200,"height":100,"overflow":"scroll","display":"none"})");
        addChildren(t, hidden, kRow, 4);
        auto *s = t.add(t.root, kScroller);
        addChildren(t, s, kRow, 4);
        t.settle();

        CHECK(press(t, nullptr, "ArrowDown"));
        CHECK(scrollDestinationY(s) == doctest::Approx(40.0f));
        CHECK(press(t, outside, "ArrowDown"));
        CHECK(scrollDestinationY(s) == doctest::Approx(80.0f));
        CHECK(scrollDestinationY(hidden) == 0.0f);
    }

    TEST_CASE("keyboard scroll: End and Home measure from the destination already in flight") {
        LayoutTree t;
        auto *s = t.add(t.root, kScroller);
        const auto rows = addChildren(t, s, kRow, 6);
        t.settle();

        CHECK(press(t, rows[0], "End"));
        CHECK(scrollDestinationY(s) == doctest::Approx(200.0f));
        CHECK_FALSE(press(t, rows[0], "End"));

        CHECK(press(t, rows[0], "Home"));
        CHECK(scrollDestinationY(s) == doctest::Approx(0.0f));
    }
}
