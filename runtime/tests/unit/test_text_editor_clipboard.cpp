#include <doctest/doctest.h>

#include "text_field_fixture.h"

#include <string>

namespace creact::test {
    using namespace creact::text_edit;

    TEST_CASE("editor: copy hands the selection to the clipboard, cut and paste ask first") {
        TextField f("copy me");
        f.select(0, 4);
        const EditOutcome copied = f.key("C", kCtrl);
        CHECK(copied.copy);
        CHECK_FALSE(copied.cut);
        CHECK(copied.copyText == "copy");
        CHECK_FALSE(copied.valueChanged);

        const EditOutcome asksToCut = f.key("X", kCtrl);
        CHECK(asksToCut.cut);
        CHECK(asksToCut.copyText == "copy");
        CHECK_FALSE(asksToCut.valueChanged);
        CHECK(f.value() == "copy me");

        const EditOutcome cut = f.editor().cut();
        CHECK(cut.copy);
        CHECK(cut.copyText == "copy");
        CHECK(cut.valueChanged);
        CHECK(f.value() == " me");

        const EditOutcome asks = f.key("V", kCtrl);
        CHECK(asks.paste);
        CHECK_FALSE(asks.valueChanged);

        f.caret(0);
        CHECK_FALSE(f.key("C", kCtrl).copy);
        CHECK(f.key("Insert", kCtrl).handled);
        CHECK(f.key("Insert", kShift).paste);
    }

    TEST_CASE("editor: paste replaces the selection and drops newlines in a single-line field") {
        TextField f("ab");
        f.select(1, 2);
        f.editor().paste("x\r\ny\tz");
        CHECK(f.value() == "axy\tz");
        CHECK(f.focus() == 5);
    }

    TEST_CASE("editor: a secure field copies and cuts nothing, and moves over its value as one word") {
        TextField f("hunter2");
        f.n.editInput().secure = true;
        f.select(0, 7);
        const EditOutcome copied = f.key("C", kCtrl);
        CHECK(copied.handled);
        CHECK_FALSE(copied.copy);
        const EditOutcome cut = f.key("X", kCtrl);
        CHECK_FALSE(cut.copy);
        CHECK_FALSE(cut.cut);
        CHECK_FALSE(f.editor().cut().valueChanged);
        CHECK(f.value() == "hunter2");

        f.caret(3);
        f.key("Right", kCtrl);
        CHECK(f.focus() == 7);
        f.key("Backspace", kCtrl);
        CHECK(f.value().empty());
    }

    TEST_CASE("editor: a type=password field is secure and copies nothing") {
        TextField f("pw");
        f.n.props.set("type", PropValue{std::string("password")});
        CHECK(isSecure(f.n));
        f.select(0, 2);
        CHECK_FALSE(f.key("C", kCtrl).copy);
    }

    TEST_CASE("editor: read-only and disabled fields select and copy but never edit") {
        TextField f("fixed");
        f.n.props.set("readOnly", PropValue{true});
        f.caret(5);
        CHECK_FALSE(f.type("x").valueChanged);
        CHECK_FALSE(f.key("Backspace").valueChanged);
        f.key("A", kCtrl);
        CHECK(f.key("C", kCtrl).copyText == "fixed");
        const EditOutcome cut = f.key("X", kCtrl);
        CHECK(cut.copy);
        CHECK_FALSE(cut.cut);
        CHECK_FALSE(f.editor().cut().valueChanged);
        CHECK_FALSE(f.key("V", kCtrl).paste);
        CHECK(f.value() == "fixed");

        TextField d("off");
        d.n.props.set("disabled", PropValue{true});
        CHECK_FALSE(d.editor().editable());
    }
}
