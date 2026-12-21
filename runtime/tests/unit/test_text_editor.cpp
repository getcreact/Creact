#include <doctest/doctest.h>

#include "text_field_fixture.h"

#include <string>

namespace creact::test {
    using namespace creact::text_edit;

    namespace {
        const std::string kEAcute = "\xC3\xA9";
    }

    TEST_CASE("editor: Left and Right move by character and collapse a selection to its edge") {
        TextField f("abc");
        f.caret(3);
        CHECK(f.key("Left").selectionChanged);
        CHECK(f.focus() == 2);
        f.key("Right");
        f.key("Right");
        CHECK(f.focus() == 3);
        CHECK(f.key("Right").handled);

        f.select(0, 3);
        f.key("Left");
        CHECK(f.anchor() == 0);
        CHECK(f.focus() == 0);
        f.select(3, 1);
        f.key("Right");
        CHECK(f.focus() == 3);
        CHECK_FALSE(f.n.editInput().edit.hasSelection());
    }

    TEST_CASE("editor: Shift extends from the anchor, Home and End jump, Ctrl+A selects all") {
        TextField f("hello");
        f.caret(2);
        f.key("Right", kShift);
        f.key("Right", kShift);
        CHECK(f.anchor() == 2);
        CHECK(f.focus() == 4);
        f.key("Home", kShift);
        CHECK(f.anchor() == 2);
        CHECK(f.focus() == 0);
        f.key("End");
        CHECK(f.anchor() == 5);
        CHECK(f.focus() == 5);
        CHECK(f.key("A", kCtrl).selectionChanged);
        CHECK(f.anchor() == 0);
        CHECK(f.focus() == 5);
    }

    TEST_CASE("editor: Ctrl+Left and Ctrl+Right jump words, with Shift they select") {
        TextField f("one two  three");
        f.caret(0);
        f.key("Right", kCtrl);
        CHECK(f.focus() == 4);
        f.key("Right", kCtrl | kShift);
        CHECK(f.anchor() == 4);
        CHECK(f.focus() == 9);
        f.key("Left", kCtrl);
        CHECK(f.focus() == 4);
        CHECK_FALSE(f.n.editInput().edit.hasSelection());
        f.caret(f.value().size());
        f.key("Left", kCtrl);
        CHECK(f.focus() == 9);
    }

    TEST_CASE("editor: the Mac keymap moves words with Option and lines with Cmd") {
        TextField f("one two");
        f.keymap = Keymap::Mac;
        f.caret(0);
        f.key("Right", kAlt);
        CHECK(f.focus() == 3);
        f.key("Right", kMeta);
        CHECK(f.focus() == 7);
        f.key("Left", kMeta | kShift);
        CHECK(f.anchor() == 7);
        CHECK(f.focus() == 0);
        CHECK(f.key("A", kMeta).selectionChanged);
        CHECK(f.focus() == 7);
        CHECK_FALSE(f.key("A", kCtrl).valueChanged);
    }

    TEST_CASE("editor: AltGr chords (Ctrl+Alt) are not shortcuts") {
        TextField f("abc");
        f.caret(1);
        CHECK_FALSE(f.key("A", kCtrl | kAlt).handled);
        CHECK_FALSE(f.key("V", kCtrl | kAlt).handled);
        CHECK(f.focus() == 1);
    }

    TEST_CASE("editor: typing inserts at the caret and replaces a selection") {
        TextField f("held");
        f.caret(3);
        const EditOutcome typed = f.type("l");
        CHECK(typed.valueChanged);
        CHECK(f.value() == "helld");
        CHECK(f.focus() == 4);

        f.select(0, 5);
        f.type("hi");
        CHECK(f.value() == "hi");
        CHECK(f.focus() == 2);
        CHECK(f.anchor() == 2);
    }

    TEST_CASE("editor: typed control characters are dropped, so a stray CR from Return inserts nothing") {
        TextField f("abc");
        f.caret(3);
        CHECK_FALSE(f.type("\r").handled);
        CHECK_FALSE(f.type("\t").handled);
        CHECK(f.value() == "abc");
        f.type("x\ny");
        CHECK(f.value() == "abcxy");
    }

    TEST_CASE("editor: Backspace and Delete remove the adjacent character or the selection") {
        TextField f("abcd");
        f.caret(2);
        CHECK(f.key("Backspace").valueChanged);
        CHECK(f.value() == "acd");
        CHECK(f.focus() == 1);
        f.key("Delete");
        CHECK(f.value() == "ad");
        CHECK(f.focus() == 1);

        f.select(0, 2);
        f.key("Delete");
        CHECK(f.value().empty());

        const EditOutcome nothing = f.key("Backspace");
        CHECK(nothing.handled);
        CHECK_FALSE(nothing.valueChanged);
    }

    TEST_CASE("editor: Ctrl+Backspace and Ctrl+Delete remove a word") {
        TextField f("one two three");
        f.caret(7);
        f.key("Backspace", kCtrl);
        CHECK(f.value() == "one  three");
        CHECK(f.focus() == 4);
        f.key("Delete", kCtrl);
        CHECK(f.value() == "one three");
        f.caret(f.value().size());
        f.key("Backspace", kCtrl);
        CHECK(f.value() == "one ");
    }

    TEST_CASE("editor: the Mac keymap deletes to the line start with Cmd+Backspace") {
        TextField f("one two");
        f.keymap = Keymap::Mac;
        f.caret(5);
        f.key("Backspace", kMeta);
        CHECK(f.value() == "wo");
        CHECK(f.focus() == 0);
    }

    TEST_CASE("editor: a surrogate pair or multi-byte character is moved over and deleted whole") {
        TextField f("a" + kGrin + kEAcute);
        f.caret(f.value().size());
        f.key("Left");
        CHECK(f.focus() == 5);
        f.key("Left");
        CHECK(f.focus() == 1);
        f.key("Delete");
        CHECK(f.value() == "a" + kEAcute);
        f.caret(f.value().size());
        f.key("Backspace");
        CHECK(f.value() == "a");
    }

    TEST_CASE("editor: Up and Down keep the column across lines in a multi-line field") {
        TextField f("abcdef\nab\nabcdef");
        f.multiline(100.0f);
        f.caret(5);
        f.key("Down");
        CHECK(f.focus() == 9);
        f.key("Down");
        CHECK(f.focus() == 15);
        f.key("Up", kShift);
        CHECK(f.anchor() == 15);
        CHECK(f.focus() == 9);
        f.key("Up");
        CHECK(f.focus() == 5);
        f.key("Up");
        CHECK(f.focus() == 0);
        f.caret(12);
        f.key("Down");
        CHECK(f.focus() == f.value().size());
    }

    TEST_CASE("editor: Home and End stay on the caret's line in a multi-line field, Ctrl takes them to the ends") {
        TextField f("one\ntwo\nsix");
        f.multiline(100.0f);
        f.caret(5);
        f.key("Home");
        CHECK(f.focus() == 4);
        f.key("End");
        CHECK(f.focus() == 7);
        f.key("End", kCtrl);
        CHECK(f.focus() == f.value().size());
        f.key("Home", kCtrl);
        CHECK(f.focus() == 0);
    }
}
