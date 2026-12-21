#include <doctest/doctest.h>

#include "string_search.h"
#include "text_editing_fixture.h"

namespace creact::test {
    namespace {
        int changesOf(const TextEditingHarness &e) {
            return e.h.count(e.field->handle, "change");
        }
    }

    TEST_CASE("text editing undo: Ctrl+Z undoes through the router and reports a change") {
        TextEditingHarness e;
        e.type("a");
        e.type("b");
        REQUIRE(e.value() == "ab");
        const int changes = changesOf(e);
        e.key("Z", CREACT_KMOD_CTRL);
        CHECK(e.value().empty());
        CHECK(changesOf(e) == changes + 1);
        CHECK(contains(e.lastChange(), R"("value":"")"));
        e.key("Y", CREACT_KMOD_CTRL);
        CHECK(e.value() == "ab");
        CHECK(changesOf(e) == changes + 2);
        CHECK(contains(e.lastChange(), R"("value":"ab")"));
    }

    TEST_CASE("text editing undo: Ctrl+Shift+Z redoes on the standard keymap") {
        TextEditingHarness e;
        e.type("a");
        e.type("b");
        e.key("Z", CREACT_KMOD_CTRL);
        REQUIRE(e.value().empty());
        const int changes = changesOf(e);
        e.key("Z", CREACT_KMOD_CTRL | CREACT_KMOD_SHIFT);
        CHECK(e.value() == "ab");
        CHECK(changesOf(e) == changes + 1);
        CHECK(contains(e.lastChange(), R"("value":"ab")"));
    }

    TEST_CASE("text editing undo: the Mac keymap undoes with Cmd+Z and redoes with Cmd+Shift+Z") {
        TextEditingHarness e;
        e.h.router->setKeymap(creact::text_edit::Keymap::Mac);
        e.type("a");
        e.type("b");
        const int changes = changesOf(e);

        e.key("Z", CREACT_KMOD_CTRL);
        CHECK(e.value() == "ab");
        CHECK(changesOf(e) == changes);

        e.key("Z", CREACT_KMOD_META);
        CHECK(e.value().empty());
        CHECK(changesOf(e) == changes + 1);
        CHECK(contains(e.lastChange(), R"("value":"")"));

        e.key("Y", CREACT_KMOD_META);
        CHECK(e.value().empty());
        CHECK(changesOf(e) == changes + 1);

        e.key("Z", CREACT_KMOD_META | CREACT_KMOD_SHIFT);
        CHECK(e.value() == "ab");
        CHECK(changesOf(e) == changes + 2);
        CHECK(contains(e.lastChange(), R"("value":"ab")"));
    }

    TEST_CASE("text editing undo: undo and redo with nothing to do send no change") {
        TextEditingHarness e(R"(,"value":"seed")");
        e.key("Z", CREACT_KMOD_CTRL);
        CHECK(e.value() == "seed");
        CHECK(changesOf(e) == 0);

        e.key("Y", CREACT_KMOD_CTRL);
        CHECK(e.value() == "seed");
        CHECK(changesOf(e) == 0);
    }

    TEST_CASE("text editing undo: typing after an undo clears redo") {
        TextEditingHarness e;
        e.type("a");
        e.type("b");
        e.key("Z", CREACT_KMOD_CTRL);
        e.type("c");
        REQUIRE(e.value() == "c");
        const int changes = changesOf(e);
        e.key("Y", CREACT_KMOD_CTRL);
        CHECK(e.value() == "c");
        CHECK(changesOf(e) == changes);
    }

    TEST_CASE("text editing undo: text after a composition is an IME commit, its own undo step") {
        TextEditingHarness e;
        e.type("a");
        e.h.send(textEvent(CREACT_EVENT_TEXT_EDITING, "k"));
        e.h.send(textEvent(CREACT_EVENT_TEXT_EDITING, "ka"));
        e.h.send(textEvent(CREACT_EVENT_TEXT_EDITING, ""));
        e.type("x");
        e.type("y");
        REQUIRE(e.value() == "axy");
        e.key("Z", CREACT_KMOD_CTRL);
        CHECK(e.value() == "ax");
        e.key("Z", CREACT_KMOD_CTRL);
        CHECK(e.value() == "a");
    }

    TEST_CASE("text editing undo: maxLength caps typing through the router") {
        TextEditingHarness e(R"(,"maxLength":2)");
        e.type("a");
        e.type("b");
        const int changes = changesOf(e);
        e.type("c");
        CHECK(e.value() == "ab");
        CHECK(changesOf(e) == changes);
    }

    TEST_CASE("text editing undo: a character dropped by maxLength is not an undo step") {
        TextEditingHarness e(R"(,"maxLength":2)");
        e.type("a");
        e.type("b");
        e.type("c");
        e.key("Z", CREACT_KMOD_CTRL);
        CHECK(e.value().empty());
    }
}
