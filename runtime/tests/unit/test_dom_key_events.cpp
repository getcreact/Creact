#include "dom_events_fixture.h"
#include "string_search.h"

#include "input/router/key_codes.h"
#include "input/router/key_names.h"

#include <string>

namespace creact::test {
    TEST_CASE("dom key events: SDL key names become W3C key values, with case from Shift and Caps Lock") {
        CHECK(w3cKey("Return", 0) == "Enter");
        CHECK(w3cKey("Keypad Enter", 0) == "Enter");
        CHECK(w3cKey("Escape", 0) == "Escape");
        CHECK(w3cKey("Up", 0) == "ArrowUp");
        CHECK(w3cKey("Left", 0) == "ArrowLeft");
        CHECK(w3cKey("PageUp", 0) == "PageUp");
        CHECK(w3cKey("Page Down", 0) == "PageDown");
        CHECK(w3cKey("Space", 0) == " ");
        CHECK(w3cKey("Left Shift", 0) == "Shift");
        CHECK(w3cKey("Right Ctrl", 0) == "Control");
        CHECK(w3cKey("Left GUI", 0) == "Meta");
        CHECK(w3cKey("Application", 0) == "ContextMenu");
        CHECK(w3cKey("A", 0) == "a");
        CHECK(w3cKey("A", CREACT_KMOD_SHIFT) == "A");
        CHECK(w3cKey("A", CREACT_KMOD_CAPS) == "A");
        CHECK(w3cKey("A", CREACT_KMOD_CAPS | CREACT_KMOD_SHIFT) == "a");
        CHECK(w3cKey("1", CREACT_KMOD_SHIFT) == "1");
        CHECK(w3cKey("Keypad 7", 0) == "7");
        CHECK(w3cKey("F5", 0) == "F5");
        CHECK(w3cKey("", 0) == "Unidentified");
        CHECK(w3cKey("ArrowUp", 0) == "ArrowUp");
        CHECK(w3cKey("Enter", 0) == "Enter");
        CHECK(w3cKey("a", CREACT_KMOD_SHIFT) == "a");
        CHECK(w3cKey("GamepadAction", 0) == "GamepadAction");
    }

    TEST_CASE("dom key events: physical key names become W3C codes, falling back to the key name") {
        CHECK(w3cCode("A", "A") == "KeyA");
        CHECK(w3cCode("1", "1") == "Digit1");
        CHECK(w3cCode("Return", "Return") == "Enter");
        CHECK(w3cCode("Keypad Enter", "Keypad Enter") == "NumpadEnter");
        CHECK(w3cCode("Keypad 3", "Keypad 3") == "Numpad3");
        CHECK(w3cCode("Left Shift", "Left Shift") == "ShiftLeft");
        CHECK(w3cCode("Right Alt", "Right Alt") == "AltRight");
        CHECK(w3cCode("Up", "Up") == "ArrowUp");
        CHECK(w3cCode("-", "-") == "Minus");
        CHECK(w3cCode("Space", "Space") == "Space");
        CHECK(w3cCode("Q", "A") == "KeyQ");
        CHECK(w3cCode("Strg", "Left Ctrl") == "ControlLeft");
        CHECK(w3cCode("Esc", "Escape") == "Escape");
        CHECK(w3cCode("KeyZ", "z") == "KeyZ");
        CHECK(w3cCode("", "") == "");
    }

    TEST_CASE("dom key events: the text editor keeps getting its own key names whatever the shell speaks") {
        CHECK(editorKeyName("Return") == "Return");
        CHECK(editorKeyName("Left") == "Left");
        CHECK(editorKeyName("Enter") == "Return");
        CHECK(editorKeyName("ArrowLeft") == "Left");
        CHECK(editorKeyName("a") == "A");
        CHECK(editorKeyName("Backspace") == "Backspace");
    }

    TEST_CASE("dom key events: a key event carries W3C key and code, the old SDL names and the modifier bits") {
        RouterHarness h;
        h.tree.settle();
        h.send(keyEvent(CREACT_EVENT_KEY_DOWN, "Return", CREACT_KMOD_CTRL | CREACT_KMOD_SHIFT));
        const std::string json = h.lastJson(h.tree.root->handle, "keyDown");

        CHECK(contains(json, "\"key\":\"Enter\""));
        CHECK(contains(json, "\"code\":\"Enter\""));
        CHECK(contains(json, "\"legacyKey\":\"Return\""));
        CHECK(contains(json, "\"mods\":3"));
        CHECK(contains(json, pathOf({h.tree.root})));
    }

    TEST_CASE("dom key events: the context-menu key and Shift+F10 open a context menu on the focused node") {
        Page p;
        p.h.router->setFocus(p.button);
        p.h.clear();
        press(p.h, "Application");
        CHECK(p.h.count(p.button->handle, "contextMenu") == 1);
        CHECK(contains(p.h.lastJson(p.button->handle, "contextMenu"), "\"detail\":0"));

        press(p.h, "F10", CREACT_KMOD_SHIFT);
        CHECK(p.h.count(p.button->handle, "contextMenu") == 2);

        press(p.h, "F10");
        CHECK(p.h.count(p.button->handle, "contextMenu") == 2);
    }

    TEST_CASE("dom key events: Enter on a focused button clicks it with detail 0; Space clicks on release") {
        Page p;
        p.h.router->setFocus(p.button);
        p.h.clear();

        p.h.send(keyEvent(CREACT_EVENT_KEY_DOWN, "Return"));
        CHECK(p.h.count(p.button->handle, "click") == 1);
        CHECK(contains(p.h.lastJson(p.button->handle, "click"), "\"detail\":0"));
        CHECK(contains(p.h.lastJson(p.button->handle, "click"), "\"pointerType\":\"\""));
        p.h.send(keyEvent(CREACT_EVENT_KEY_UP, "Return"));

        p.h.send(keyEvent(CREACT_EVENT_KEY_DOWN, "Space"));
        CHECK(p.h.count(p.button->handle, "click") == 1);
        p.h.send(keyEvent(CREACT_EVENT_KEY_UP, "Space"));
        CHECK(p.h.count(p.button->handle, "click") == 2);
    }

    TEST_CASE("dom key events: a prevented keyDown does not activate, and a disabled button never does") {
        Page p;
        p.h.router->setFocus(p.button);
        preventWhere(p.h, "keyDown", "Enter");
        p.h.clear();
        press(p.h, "Return");
        CHECK_FALSE(p.h.saw(p.button->handle, "click"));

        Page q;
        q.h.tree.props(q.button, R"({"disabled":true})");
        q.h.router->setFocus(q.button);
        q.h.clear();
        press(q.h, "Return");
        press(q.h, "Space");
        CHECK_FALSE(q.h.saw(q.button->handle, "click"));
    }

    TEST_CASE("dom key events: the gamepad's confirm activates the focused button like Enter") {
        Page p;
        p.h.router->setFocus(p.button);
        p.h.clear();
        p.h.send(gamepadButton(CREACT_EVENT_GAMEPAD_BUTTON_DOWN, CREACT_GAMEPAD_BUTTON_SOUTH));

        CHECK(p.h.count(p.button->handle, "click") == 1);
    }
}
