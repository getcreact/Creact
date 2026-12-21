#include <doctest/doctest.h>

#include "string_search.h"
#include "text_editing_fixture.h"

#include <string>
#include <vector>

namespace creact::test {
    TEST_CASE("text editing: typing edits the focused field and reports a change with the new value and caret") {
        TextEditingHarness f;
        CHECK(f.type("h"));
        CHECK(f.type("i"));
        CHECK(f.value() == "hi");
        CHECK(f.h.count(f.field->handle, "textInput") == 2);
        CHECK(f.h.count(f.field->handle, "change") == 2);
        const std::string change = f.lastChange();
        CHECK(contains(change, R"("value":"hi")"));
        CHECK(contains(change, R"("selectionStart":2)"));
        CHECK(contains(change, R"("selectionEnd":2)"));
    }

    TEST_CASE("text editing: change offsets are UTF-16 code units") {
        TextEditingHarness f;
        f.type("a\xF0\x9F\x98\x80");
        CHECK(contains(f.lastChange(), R"("selectionStart":3)"));
        f.key("Left");
        CHECK(contains(f.lastSelect(), R"("selectionStart":1)"));
        f.key("Left", CREACT_KMOD_SHIFT);
        f.key("Right", CREACT_KMOD_SHIFT);
        f.key("Right", CREACT_KMOD_SHIFT);
        const std::string select = f.lastSelect();
        CHECK(contains(select, R"("selectionStart":1)"));
        CHECK(contains(select, R"("selectionEnd":3)"));
    }

    TEST_CASE("text editing: arrow keys move the caret and report select, not change") {
        TextEditingHarness f;
        f.type("abc");
        f.h.clear();
        CHECK(f.key("Left"));
        CHECK(f.h.count(f.field->handle, "select") == 1);
        CHECK_FALSE(f.h.saw(f.field->handle, "change"));
        CHECK(f.field->editInput().edit.focus == 2);
    }

    TEST_CASE("text editing: a composition left open when focus moves does not hold keys in the next field") {
        TextEditingHarness f;
        PrimitiveNode *next = f.h.tree.add(f.h.tree.root, R"({"width":200,"height":24,"fontSize":16,"value":"xy"})",
                                           PrimitiveType::TextInput);
        f.h.tree.settle();
        f.h.send(textEvent(CREACT_EVENT_TEXT_EDITING, "ka"));
        f.h.router->setFocus(next);

        f.key("Backspace");
        CHECK(next->paint.textValue == "x");
    }

    TEST_CASE("text editing: preventDefault on keyDown or textInput keeps the field as it was") {
        TextEditingHarness f;
        f.type("abc");
        f.preventOn("keyDown");
        f.key("Backspace");
        CHECK(f.value() == "abc");

        TextEditingHarness g;
        g.preventOn("textInput");
        g.type("x");
        CHECK(g.value().empty());
        CHECK(g.h.saw(g.field->handle, "textInput"));
        CHECK_FALSE(g.h.saw(g.field->handle, "change"));
    }

    TEST_CASE("text editing: a prevented keyDown blocks the character it would type, and only that one") {
        TextEditingHarness f;
        std::string err;
        REQUIRE(f.h.js->evalBundle("__cr_input.subscribe(function (h, json) {"
                                   "  var e = JSON.parse(json);"
                                   "  return e.type === 'keyDown' && e.key === 'a' ? 2 : 0;"
                                   "});",
                                   "<prevent-a>", &err));
        f.h.send(keyEvent(CREACT_EVENT_KEY_DOWN, "a", CREACT_KMOD_NONE));
        f.type("a");
        f.h.send(keyEvent(CREACT_EVENT_KEY_UP, "a", CREACT_KMOD_NONE));
        f.h.send(keyEvent(CREACT_EVENT_KEY_DOWN, "1", CREACT_KMOD_NONE));
        f.type("1");
        f.h.send(keyEvent(CREACT_EVENT_KEY_UP, "1", CREACT_KMOD_NONE));

        CHECK(f.value() == "1");
        CHECK(f.h.count(f.field->handle, "textInput") == 1);
    }

    TEST_CASE("text editing: a control-character text event (Return's CR, Tab's HT) is never delivered or inserted") {
        TextEditingHarness f;
        f.type("abc");
        f.h.clear();
        CHECK_FALSE(f.type("\r"));
        CHECK_FALSE(f.type("\t"));
        CHECK_FALSE(f.h.saw(f.field->handle, "textInput"));
        CHECK(f.value() == "abc");
    }

    TEST_CASE("text editing: submit then clear, the app's empty value wins and resets the caret") {
        TextEditingHarness f;
        f.h.driver.onEvent = [&](uint32_t handle, const std::string &json) {
            if (isEventFor(handle, json, f.field->handle, "keyDown") && contains(json, R"("key":"Enter")")) {
                f.h.tree.props(f.field, R"({"value":""})");
            }
        };
        f.type("buy milk");
        f.key("Return");
        f.type("\r");
        CHECK(f.value().empty());
        CHECK(f.field->editInput().edit.focus == 0);
        CHECK(f.field->editInput().edit.anchor == 0);
        f.type("x");
        CHECK(f.value() == "x");
    }

    TEST_CASE("text editing: an app clearing the value after the event still resets the field") {
        TextEditingHarness f;
        f.type("draft");
        f.key("Left", CREACT_KMOD_SHIFT);
        f.key("Return");
        f.h.tree.props(f.field, R"({"value":""})");
        f.type("n");
        CHECK(f.value() == "n");
        CHECK(f.field->editInput().edit.focus == 1);
    }

    TEST_CASE("text editing: an app rejecting an edit resends its value and the field follows it") {
        TextEditingHarness f;
        f.h.driver.onEvent = [&](uint32_t handle, const std::string &json) {
            if (isEventFor(handle, json, f.field->handle, "change")) f.h.tree.props(f.field, R"({"value":"AB"})");
        };
        f.type("a");
        CHECK(f.value() == "AB");
        CHECK(f.field->editInput().edit.focus == 1);
    }

    TEST_CASE("text editing: with key repeat off a held key acts once") {
        TextEditingHarness f;
        PlatformConventions conventions;
        conventions.keyRepeat = CREACT_KEY_REPEAT_OFF;
        f.h.router->setConventions(&conventions);
        f.type("ab");

        creact_event held = keyEvent(CREACT_EVENT_KEY_DOWN, "Backspace");
        CHECK(f.h.send(held));
        held.data.key.repeat = 1;
        CHECK_FALSE(f.h.send(held));
        CHECK(f.value() == "a");
        CHECK(f.h.count(f.field->handle, "keyDown") == 1);

        creact_event letter = keyEvent(CREACT_EVENT_KEY_DOWN, "B");
        letter.data.key.repeat = 1;
        f.h.send(letter);
        f.type("b");
        CHECK(f.value() == "a");

        conventions.keyRepeat = CREACT_KEY_REPEAT_ON;
        CHECK(f.h.send(held));
        CHECK(f.value().empty());
    }

    TEST_CASE("text editing: a disabled field ignores typing and sends no change") {
        TextEditingHarness f(R"(,"disabled":true)");
        f.type("x");
        CHECK(f.value().empty());
        CHECK_FALSE(f.h.saw(f.field->handle, "change"));
    }

    TEST_CASE("text editing: keys are left alone while an IME composition is open") {
        TextEditingHarness f;
        f.type("ab");
        f.h.send(textEvent(CREACT_EVENT_TEXT_EDITING, "ka"));
        f.key("Backspace");
        CHECK(f.value() == "ab");
        f.type("\xE3\x81\x8B");
        CHECK(f.value() == "ab\xE3\x81\x8B");
        f.key("Backspace");
        CHECK(f.value() == "ab");
    }

    TEST_CASE("text editing: Enter in a multi-line field inserts a newline, and the change escapes it") {
        TextEditingHarness f(R"(,"multiline":true,"height":80)");
        f.type("a");
        f.key("Return");
        f.type("b");
        CHECK(f.value() == "a\nb");
        CHECK(contains(f.lastChange(), R"("value":"a\nb")"));
    }

    TEST_CASE("text editing: the IME rect's caret offset follows the caret") {
        RouterHarness h;
        MeasureScope measure{h.tree.layout};
        std::vector<TextInputArea> areas;
        h.router->setTextInputSink([&](const TextInputArea &a) { areas.push_back(a); });
        PrimitiveNode *field = h.tree.add(h.tree.root, R"({"width":200,"height":24,"fontSize":16,"value":"abc"})",
                                          PrimitiveType::TextInput);
        h.tree.settle();
        h.router->setFocus(field);
        h.tick();
        REQUIRE_FALSE(areas.empty());
        CHECK(areas.back().caret == doctest::Approx(24.0f));
        h.send(keyEvent(CREACT_EVENT_KEY_DOWN, "Home", CREACT_KMOD_NONE));
        h.tick();
        CHECK(areas.back().caret == doctest::Approx(0.0f));
    }
}
