#include <doctest/doctest.h>

#include "layout_fixture.h"
#include "measure_scope.h"
#include "router_harness.h"

#include "input/router/soft_keyboard_reveal.h"

namespace creact::test {
    namespace {
        constexpr const char *kScroller = R"({"width":200,"height":300,"overflow":"scroll"})";
        constexpr const char *kRow = R"({"height":100,"flexShrink":0})";
    }

    TEST_CASE("soft keyboard reveal: a field under the keyboard scrolls up just above it") {
        LayoutTree t;
        auto *s = t.add(t.root, kScroller);
        t.add(s, kRow);
        t.add(s, kRow);
        auto *field = t.add(s, kRow);
        t.add(s, kRow);
        t.settle();

        CHECK(revealAboveSoftKeyboard(field, 200.0f));
        CHECK(s->layout.scrollY == doctest::Approx(100.0f));
    }

    TEST_CASE("soft keyboard reveal: a field already above the keyboard stays where it is") {
        LayoutTree t;
        auto *s = t.add(t.root, kScroller);
        auto *field = t.add(s, kRow);
        t.add(s, kRow);
        t.add(s, kRow);
        t.add(s, kRow);
        t.settle();

        CHECK_FALSE(revealAboveSoftKeyboard(field, 200.0f));
        CHECK(s->layout.scrollY == 0.0f);
    }

    TEST_CASE("soft keyboard reveal: without room to scroll nothing moves") {
        LayoutTree t;
        auto *box = t.add(t.root, R"({"width":200,"height":300})");
        t.add(box, kRow);
        t.add(box, kRow);
        auto *field = t.add(box, kRow);
        t.settle();

        CHECK_FALSE(revealAboveSoftKeyboard(field, 200.0f));
    }

    TEST_CASE("soft keyboard reveal: the router reveals the focused text field and nothing else") {
        RouterHarness h;
        MeasureScope measure{h.tree.layout};
        auto *s = h.tree.add(h.tree.root, kScroller);
        h.tree.add(s, kRow);
        h.tree.add(s, kRow);
        auto *box = h.tree.add(s, kRow);
        auto *field = h.tree.add(s, R"({"width":200,"height":100,"flexShrink":0})", PrimitiveType::TextInput);
        h.tree.add(s, kRow);
        h.tree.add(s, kRow);
        h.tree.settle();

        h.router->setFocus(box);
        CHECK_FALSE(h.router->revealFocusedFieldAbove(200.0f));

        h.router->setFocus(field);
        const float focusedScroll = s->layout.scrollY;
        h.router->takeVisualDirty();
        CHECK(h.router->revealFocusedFieldAbove(200.0f));
        CHECK(s->layout.scrollY == doctest::Approx(focusedScroll + 100.0f));
        CHECK(h.router->takeVisualDirty());
    }
}
