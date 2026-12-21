#include <doctest/doctest.h>

#include "text_field_fixture.h"

#include <string>

namespace creact::test {
    using namespace creact::text_edit;

    TEST_CASE("editor: Tab focus selects all of a single-line field, programmatic focus starts at the end") {
        TextField f("text");
        CHECK(f.editor().focusGained(FocusCause::Traversal).selectionChanged);
        CHECK(f.anchor() == 0);
        CHECK(f.focus() == 4);

        TextField g("text");
        g.caret(0);
        g.editor().focusGained(FocusCause::Programmatic);
        CHECK(g.focus() == 4);
        g.caret(1);
        CHECK_FALSE(g.editor().focusGained(FocusCause::Programmatic).selectionChanged);
        CHECK(g.focus() == 1);

        TextField h("text");
        CHECK_FALSE(h.editor().focusGained(FocusCause::Pointer).selectionChanged);
    }

    TEST_CASE("editor: a value the app replaced clamps the selection, and an empty value resets it") {
        TextField f("hello world");
        f.select(2, 11);
        f.n.paint.textValue = "hey";
        syncEditState(f.n);
        CHECK(f.anchor() == 2);
        CHECK(f.focus() == 3);

        f.n.paint.textValue.clear();
        const uint32_t before = f.n.editInput().edit.revision;
        syncEditState(f.n);
        CHECK(f.anchor() == 0);
        CHECK(f.focus() == 0);
        CHECK(f.n.editInput().edit.revision != before);

        f.n.paint.textValue = kGrin + "x";
        f.select(2, 2);
        syncEditState(f.n);
        CHECK(f.focus() == 0);
    }

    TEST_CASE("editor: a changed caretPos prop places the caret in UTF-16 units, an unchanged one leaves it") {
        TextField f("a" + kGrin + "b");
        f.n.editInput().caretPos = 3;
        syncEditState(f.n);
        CHECK(f.focus() == 5);
        CHECK(f.anchor() == 5);
        f.caret(0);
        syncEditState(f.n);
        CHECK(f.focus() == 0);
        f.n.editInput().caretPos = 2;
        syncEditState(f.n);
        CHECK(f.focus() == 1);
    }
}
