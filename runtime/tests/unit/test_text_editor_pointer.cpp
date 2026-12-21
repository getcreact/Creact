#include <doctest/doctest.h>

#include "text_field_fixture.h"

#include <string>

namespace creact::test {
    using namespace creact::text_edit;

    TEST_CASE("editor: a click lands on the nearest character boundary") {
        TextField f("abcd");
        f.click(0.0f);
        CHECK(f.focus() == 0);
        f.click(3.9f);
        CHECK(f.focus() == 0);
        f.click(4.1f);
        CHECK(f.focus() == 1);
        f.click(17.0f);
        CHECK(f.focus() == 2);
        f.click(500.0f);
        CHECK(f.focus() == 4);
        f.click(-20.0f);
        CHECK(f.focus() == 0);
        CHECK_FALSE(f.n.editInput().edit.hasSelection());
    }

    TEST_CASE("editor: drag selects, Shift+click extends, double-click takes a word and triple-click all") {
        TextField f("hello big world");
        f.click(8.0f);
        TextEditor drag = f.editor();
        drag.pointerDrag(40.0f, 12.0f);
        CHECK(f.anchor() == 1);
        CHECK(f.focus() == 5);
        drag.pointerDrag(0.0f, 12.0f);
        CHECK(f.anchor() == 1);
        CHECK(f.focus() == 0);
        drag.pointerUp();
        CHECK_FALSE(f.editor().pointerDrag(80.0f, 12.0f).handled);

        f.click(16.0f);
        f.click(80.0f, 12.0f, 1, true);
        CHECK(f.anchor() == 2);
        CHECK(f.focus() == 10);

        f.click(52.0f, 12.0f, 2);
        CHECK(f.anchor() == 6);
        CHECK(f.focus() == 9);
        f.editor().pointerDrag(110.0f, 12.0f);
        CHECK(f.anchor() == 6);
        CHECK(f.focus() == 15);
        f.editor().pointerDrag(2.0f, 12.0f);
        CHECK(f.anchor() == 9);
        CHECK(f.focus() == 0);

        f.click(52.0f, 12.0f, 3);
        CHECK(f.anchor() == 0);
        CHECK(f.focus() == 15);
    }

    TEST_CASE("editor: a click in a multi-line field picks the row from y, triple-click picks the line") {
        TextField f("ab\ncdef\ng");
        f.multiline(100.0f);
        f.click(9.0f, 20.0f);
        CHECK(f.focus() == 4);
        f.click(100.0f, 5.0f);
        CHECK(f.focus() == 2);
        f.click(0.0f, 90.0f);
        CHECK(f.focus() == 8);
        f.click(9.0f, 20.0f, 3);
        CHECK(f.anchor() == 3);
        CHECK(f.focus() == 7);
    }

    TEST_CASE("editor: a click in a secure field hit-tests the bullets and maps back to the value") {
        TextField f("a" + kGrin + "b");
        f.n.editInput().secure = true;
        f.click(9.0f);
        CHECK(f.focus() == 1);
        f.click(17.0f);
        CHECK(f.focus() == 5);
        f.click(2.0f, 12.0f, 2);
        CHECK(f.anchor() == 0);
        CHECK(f.focus() == f.value().size());
    }
}
