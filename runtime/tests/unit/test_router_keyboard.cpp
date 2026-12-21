#include "event_builders.h"
#include "router_harness.h"

#include "creact/creact_event.h"

#include <doctest/doctest.h>

#include <cstddef>
#include <cstring>
#include <string>

namespace creact::test {
    namespace {
        creact_event keyDown(const char *key, bool repeat) {
            creact_event e = keyEvent(CREACT_EVENT_KEY_DOWN, key);
            e.data.key.repeat = repeat ? 1 : 0;

            return e;
        }

        creact_event textEditing(const char *text, int cursorBytes, int lengthBytes) {
            creact_event e = textEvent(CREACT_EVENT_TEXT_EDITING, text);
            e.data.text.cursor = cursorBytes;
            e.data.text.length = lengthBytes;

            return e;
        }

        creact_event textInputFullOfQuotes() {
            creact_event e = bareEvent(CREACT_EVENT_TEXT_INPUT);
            std::memset(e.data.text.text, '"', sizeof(e.data.text.text) - 1);

            return e;
        }

        std::string escapedQuotes(size_t count) {
            std::string escaped;
            for (size_t i = 0; i < count; ++i) escaped += "\\\"";

            return escaped;
        }

        bool contains(const std::string &json, const std::string &part) {
            return json.find(part) != std::string::npos;
        }

        struct FocusedRoot {
            RouterHarness h;

            FocusedRoot() {
                h.tree.settle();
                h.router->setFocus(h.tree.root);
            }

            std::string last(const char *type) const { return h.lastJson(h.tree.root->handle, type); }
        };
    }

    TEST_CASE("router keyboard: key repeat reaches JS") {
        FocusedRoot f;

        f.h.send(keyDown("A", true));
        CHECK(contains(f.last("keyDown"), "\"repeat\":true"));

        f.h.send(keyDown("A", false));
        CHECK(contains(f.last("keyDown"), "\"repeat\":false"));
    }

    TEST_CASE("router keyboard: held d-pad repeats are flagged as repeats") {
        FocusedRoot f;

        f.h.send(gamepadButton(CREACT_EVENT_GAMEPAD_BUTTON_DOWN, CREACT_GAMEPAD_BUTTON_DPAD_DOWN));
        CHECK(contains(f.last("keyDown"), "\"repeat\":false"));

        for (int frame = 0; frame < 60; ++frame) f.h.tick();
        CHECK(f.h.count(f.h.tree.root->handle, "keyDown") > 1);
        CHECK(contains(f.last("keyDown"), "\"repeat\":true"));
    }

    TEST_CASE("router keyboard: composition offsets reach JS in UTF-16 code units") {
        FocusedRoot f;

        f.h.send(textEditing("\xF0\x9F\x98\x80\xE6\x97\xA5x", 7, 1));
        const std::string json = f.last("compositionUpdate");

        CHECK(contains(json, "\"start\":3"));
        CHECK(contains(json, "\"length\":1"));
    }

    TEST_CASE("router keyboard: a maximum-length text commit reaches JS intact") {
        FocusedRoot f;
        const creact_event commit = textInputFullOfQuotes();

        f.h.send(commit);

        const std::string expected = "\"text\":\"" + escapedQuotes(sizeof(commit.data.text.text) - 1) + "\"";
        CHECK(contains(f.last("textInput"), expected));
    }
}
