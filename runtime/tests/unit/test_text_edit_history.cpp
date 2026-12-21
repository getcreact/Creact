#include <doctest/doctest.h>

#include "text_field_fixture.h"

#include <string>

namespace creact::test {
    using namespace creact::text_edit;

    TEST_CASE("undo: a run of typing is one step, and undo reports a change") {
        TextField f;
        f.typeEach("abc");
        const EditOutcome out = f.undo();
        CHECK(out.handled);
        CHECK(out.valueChanged);
        CHECK(out.selectionChanged);
        CHECK(f.value().empty());
        CHECK(f.focus() == 0);

        const EditOutcome again = f.redo();
        CHECK(again.valueChanged);
        CHECK(f.value() == "abc");
        CHECK(f.focus() == 3);
    }

    TEST_CASE("undo: a word boundary, a pause or a caret move starts a new step") {
        TextField f;
        f.typeEach("one two");
        f.undo();
        CHECK(f.value() == "one ");
        f.undo();
        CHECK(f.value().empty());

        TextField p;
        p.typeEach("ab");
        p.now += 5000.0;
        p.typeEach("cd");
        p.undo();
        CHECK(p.value() == "ab");

        TextField m;
        m.typeEach("abcd");
        m.key("Left");
        m.key("Right");
        m.typeEach("ef");
        m.undo();
        CHECK(m.value() == "abcd");
        CHECK(m.focus() == 4);
        m.undo();
        CHECK(m.value().empty());
    }

    TEST_CASE("undo: Backspace and Delete runs coalesce, and undo restores the caret") {
        TextField f("hello world");
        f.key("Backspace");
        f.key("Backspace");
        f.key("Backspace");
        CHECK(f.value() == "hello wo");
        f.undo();
        CHECK(f.value() == "hello world");
        CHECK(f.anchor() == 11);
        CHECK(f.focus() == 11);

        f.select(0, 0);
        f.key("Delete");
        f.key("Delete");
        CHECK(f.value() == "llo world");
        f.undo();
        CHECK(f.value() == "hello world");
        CHECK(f.focus() == 0);
    }

    TEST_CASE("undo: replacing a selection restores the selection, paste and cut are their own steps") {
        TextField f("hello");
        f.select(1, 4);
        f.typeEach("EY");
        CHECK(f.value() == "hEYo");
        f.undo();
        CHECK(f.value() == "hello");
        CHECK(f.anchor() == 1);
        CHECK(f.focus() == 4);

        TextField p("ab");
        p.typeEach("c");
        p.editor().paste("XYZ");
        p.typeEach("d");
        CHECK(p.value() == "abcXYZd");
        p.undo();
        CHECK(p.value() == "abcXYZ");
        p.undo();
        CHECK(p.value() == "abc");

        TextField c("cut me");
        c.select(0, 4);
        CHECK(c.key("X", kCtrl).cut);
        CHECK(c.editor().cut().copy);
        CHECK(c.value() == "me");
        c.undo();
        CHECK(c.value() == "cut me");
        CHECK(c.anchor() == 0);
        CHECK(c.focus() == 4);
    }

    TEST_CASE("undo: an IME commit or multi-character text is a step of its own") {
        TextField f;
        f.typeEach("ab");
        f.editor().type("x", true);
        f.typeEach("c");
        f.undo();
        CHECK(f.value() == "abx");
        f.undo();
        CHECK(f.value() == "ab");

        TextField g;
        g.typeEach("a");
        g.type(kGrin + "!");
        g.undo();
        CHECK(g.value() == "a");
    }

    TEST_CASE("undo: a new edit drops the redo side") {
        TextField f;
        f.typeEach("ab");
        f.now += 5000.0;
        f.typeEach("cd");
        f.undo();
        CHECK(f.value() == "ab");
        f.typeEach("X");
        CHECK(f.value() == "abX");
        const EditOutcome out = f.redo();
        CHECK(out.handled);
        CHECK_FALSE(out.valueChanged);
        CHECK(f.value() == "abX");
    }

    TEST_CASE("undo: Ctrl+Shift+Z redoes, the Mac keymap uses Cmd+Z and Cmd+Shift+Z") {
        TextField f;
        f.typeEach("ab");
        f.undo();
        f.key("Z", kCtrl | kShift);
        CHECK(f.value() == "ab");

        TextField m;
        m.keymap = Keymap::Mac;
        m.typeEach("ab");
        m.key("Z", kMeta);
        CHECK(m.value().empty());
        m.key("Z", kMeta | kShift);
        CHECK(m.value() == "ab");
        CHECK_FALSE(m.key("Y", kCtrl).handled);
    }

    TEST_CASE("undo: nothing to undo is handled without a change") {
        TextField f("abc");
        const EditOutcome out = f.undo();
        CHECK(out.handled);
        CHECK_FALSE(out.valueChanged);
        CHECK(f.value() == "abc");
    }

    TEST_CASE("undo: a value set by the app clears the history, its echo of the editor's own value does not") {
        TextField f;
        f.typeEach("abc");
        f.setValueFromApp("abc");
        f.undo();
        CHECK(f.value().empty());

        TextField g;
        g.typeEach("abc");
        g.setValueFromApp("ABC");
        const EditOutcome out = g.undo();
        CHECK_FALSE(out.valueChanged);
        CHECK(g.value() == "ABC");
    }

    TEST_CASE("undo: read-only and disabled fields refuse undo and redo") {
        TextField f;
        f.typeEach("abc");
        f.n.props.set("readOnly", true);
        CHECK_FALSE(f.undo().valueChanged);
        CHECK(f.value() == "abc");
        f.n.props.set("readOnly", false);
        f.n.props.set("disabled", true);
        CHECK_FALSE(f.undo().valueChanged);
        f.n.props.set("disabled", false);
        f.undo();
        CHECK(f.value().empty());
    }

    TEST_CASE("undo: Enter in a multi-line field undoes with the typing around it in word steps") {
        TextField f;
        f.multiline(100.0f);
        f.typeEach("ab");
        f.key("Return");
        f.typeEach("cd");
        CHECK(f.value() == "ab\ncd");
        f.undo();
        CHECK(f.value() == "ab\n");
        f.undo();
        CHECK(f.value().empty());
    }
}
