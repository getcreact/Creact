#include <doctest/doctest.h>

#include "text_field_fixture.h"

namespace creact::test {
    using namespace creact::text_edit;

    TEST_CASE("editor keys: Page Up and Page Down move by the visible rows and clamp to the text edges") {
        TextField f("l0\nl1\nl2\nl3\nl4\nl5");
        f.multiline(48.0f);
        f.caret(0);
        f.key("Page Down");
        CHECK(f.focus() == 9);
        f.key("Page Down");
        CHECK(f.focus() == f.value().size());
        f.key("Page Up");
        CHECK(f.focus() == 8);
        f.key("Page Up");
        CHECK(f.focus() == 0);
    }

    TEST_CASE("editor keys: Mac Ctrl+A and Ctrl+E go to the line edges, Cmd+Up and Cmd+Down to the text edges") {
        TextField f("abc\ndef");
        f.keymap = Keymap::Mac;
        f.multiline();
        f.caret(5);
        f.key("E", kCtrl);
        CHECK(f.focus() == 7);
        f.key("A", kCtrl);
        CHECK(f.focus() == 4);
        f.key("Up", kMeta);
        CHECK(f.focus() == 0);
        f.key("Down", kMeta);
        CHECK(f.focus() == 7);
    }

    TEST_CASE("editor keys: Mac Up and Down in a single-line field jump to the text edges") {
        TextField f("hello");
        f.keymap = Keymap::Mac;
        f.caret(2);
        f.key("Up");
        CHECK(f.focus() == 0);
        f.caret(2);
        f.key("Down", kShift);
        CHECK(f.anchor() == 2);
        CHECK(f.focus() == 5);
    }

    TEST_CASE("editor keys: Mac Cmd+Delete erases to the line end, Option+Delete to the word end") {
        TextField f("abc\ndef");
        f.keymap = Keymap::Mac;
        f.multiline();
        f.caret(4);
        CHECK(f.key("Delete", kMeta).valueChanged);
        CHECK(f.value() == "abc\n");

        TextField g("one two");
        g.keymap = Keymap::Mac;
        g.caret(0);
        g.key("Delete", kAlt);
        CHECK(g.value() == " two");
    }

    TEST_CASE("editor keys: Shift+Delete cuts and Ctrl+Y redoes") {
        TextField f("hello");
        f.select(0, 2);
        CHECK(f.key("Delete", kShift).cut);
        const EditOutcome cut = f.editor().cut();
        CHECK(cut.copy);
        CHECK(cut.copyText == "he");
        CHECK(f.value() == "llo");
        f.key("Z", kCtrl);
        CHECK(f.value() == "hello");
        CHECK(f.key("Y", kCtrl).valueChanged);
        CHECK(f.value() == "llo");
    }

    TEST_CASE("editor keys: Ctrl+Shift+A is not select all") {
        TextField f("hello");
        f.caret(2);
        CHECK_FALSE(f.key("A", kCtrl | kShift).handled);
        CHECK_FALSE(f.n.editInput().edit.hasSelection());
    }

    TEST_CASE("editor keys: pasting only control characters deletes the selection, or changes nothing") {
        TextField f("hello");
        f.select(0, 2);
        CHECK(f.editor().paste("\x01\x02").valueChanged);
        CHECK(f.value() == "llo");

        f.caret(1);
        CHECK_FALSE(f.editor().paste("\x01").valueChanged);
        CHECK(f.value() == "llo");
    }

    TEST_CASE("editor keys: Shift+Up and Shift+Down extend the selection and keep the anchor") {
        TextField f("abc\ndef");
        f.multiline();
        f.caret(5);
        f.key("Up", kShift);
        CHECK(f.anchor() == 5);
        CHECK(f.focus() == 1);
        f.key("Down", kShift);
        CHECK(f.anchor() == 5);
        CHECK(f.focus() == 5);
    }

    TEST_CASE("editor keys: dragging a word selection backwards past the first word keeps that word selected") {
        TextField f("one two three");
        CHECK(f.editor().pointerDown(42.0f, 12.0f, false, 2).selectionChanged);
        CHECK(f.anchor() == 4);
        CHECK(f.focus() == 7);
        f.editor().pointerDrag(2.0f, 12.0f);
        CHECK(f.anchor() == 7);
        CHECK(f.focus() == 0);
    }

    TEST_CASE("editor keys: Return, Shift+Return and Keypad Enter insert a line break in a multi-line field only") {
        TextField f("ab");
        f.multiline();
        f.caret(1);
        CHECK(f.key("Return", kShift).valueChanged);
        CHECK(f.value() == "a\nb");
        CHECK(f.focus() == 2);
        CHECK(f.key("Return").valueChanged);
        CHECK(f.value() == "a\n\nb");
        CHECK(f.key("Keypad Enter").valueChanged);
        CHECK(f.value() == "a\n\n\nb");

        TextField single("ab");
        single.caret(1);
        CHECK_FALSE(single.key("Return").handled);
        CHECK(single.value() == "ab");
    }
}
