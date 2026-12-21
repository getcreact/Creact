#include <doctest/doctest.h>

#include "field_area_fixture.h"

#include "creact/creact_event.h"

namespace creact::test {
    TEST_CASE("field wrap navigation: Home and End go to the visual line's edges") {
        TextArea a("hello world foo");
        a.caret(2);
        a.key("End");
        CHECK(a.focus() == 5);
        CHECK(a.caretLine() == 0);
        a.caret(12);
        a.key("Home");
        CHECK(a.focus() == 6);
        CHECK(a.caretLine() == 1);
        a.key("End");
        CHECK(a.focus() == 15);

        TextArea b("abcdefghijklmnop");
        b.caret(3);
        b.key("End");
        CHECK(b.focus() == 10);
        CHECK(b.n.editInput().edit.upstream);
        CHECK(b.caretLine() == 0);
        b.key("Home");
        CHECK(b.focus() == 0);
        CHECK_FALSE(b.n.editInput().edit.upstream);

        b.caret(3);
        b.key("End", CREACT_KMOD_SHIFT);
        CHECK(b.n.editInput().edit.anchor == 3);
        CHECK(b.focus() == 10);
    }

    TEST_CASE("field wrap navigation: Up and Down move by visual line and keep the column") {
        TextArea a("hello world foo");
        a.caret(2);
        a.key("Down");
        CHECK(a.focus() == 8);
        CHECK(a.caretLine() == 1);
        a.key("Up");
        CHECK(a.focus() == 2);

        TextArea b("abcdefghijklmnopqrst\nab");
        b.caret(20);
        b.key("Up");
        CHECK(b.focus() == 10);
        CHECK(b.n.editInput().edit.upstream);
        CHECK(b.caretLine() == 0);
        b.key("Down");
        CHECK(b.focus() == 20);
        CHECK(b.caretLine() == 1);
        b.key("Down");
        CHECK(b.focus() == 23);
        b.key("Up");
        CHECK(b.focus() == 20);
    }

    TEST_CASE("field wrap navigation: a click picks the visual line, past a wrapped line's end it stays on that line") {
        TextArea a("hello world foo");
        a.click(18.0f, 20.0f);
        CHECK(a.focus() == 8);
        a.click(70.0f, 4.0f);
        CHECK(a.focus() == 5);
        CHECK(a.caretLine() == 0);

        TextArea b("abcdefghijklmnop");
        b.click(79.0f, 4.0f);
        CHECK(b.focus() == 10);
        CHECK(b.n.editInput().edit.upstream);
        CHECK(b.caretLine() == 0);
        b.click(1.0f, 20.0f);
        CHECK(b.focus() == 10);
        CHECK_FALSE(b.n.editInput().edit.upstream);
        CHECK(b.caretLine() == 1);
    }
}
