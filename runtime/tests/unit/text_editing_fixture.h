#ifndef CREACT_TESTS_UNIT_TEXT_EDITING_FIXTURE_H
#define CREACT_TESTS_UNIT_TEXT_EDITING_FIXTURE_H

#include <doctest/doctest.h>

#include "measure_scope.h"
#include "router_harness.h"

#include "creact/creact_event.h"
#include "text_edit/text_editor.h"

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace creact::test {
    struct FakeClipboard {
        std::vector<std::string> writes;
        std::string contents;
        bool async = false;
        creact::ClipboardReadDone pending;
        int reads = 0;

        creact::ClipboardSink sink() {
            creact::ClipboardSink s;
            s.write = [this](const char *utf8) {
                writes.emplace_back(utf8);
                contents = utf8;

                return true;
            };
            s.read = [this](creact::ClipboardReadDone done) {
                ++reads;
                if (async) pending = std::move(done);
                else done(contents.c_str(), true);
            };

            return s;
        }
    };

    struct TextEditingHarness {
        RouterHarness h;
        MeasureScope measure{h.tree.layout};
        FakeClipboard clipboard;
        creact::PrimitiveNode *field = nullptr;
        double clock = 1000.0;

        explicit TextEditingHarness(const char *extra = "") {
            h.router->setKeymap(creact::text_edit::Keymap::Standard);
            h.router->setClipboard(clipboard.sink());
            field = h.tree.add(h.tree.root, std::string(R"({"width":200,"height":24,"fontSize":16)") + extra + "}",
                               creact::PrimitiveType::TextInput);
            h.tree.settle();
            h.router->setFocus(field);
            h.clear();
        }

        const std::string &value() const { return field->paint.textValue; }

        bool key(const char *name, uint16_t mods = CREACT_KMOD_NONE) {
            const bool handled = h.send(keyEvent(CREACT_EVENT_KEY_DOWN, name, mods));
            h.send(keyEvent(CREACT_EVENT_KEY_UP, name, mods));

            return handled;
        }

        bool type(const char *text) { return h.send(textEvent(CREACT_EVENT_TEXT_INPUT, text)); }

        void press(float x, float y, uint16_t mods = CREACT_KMOD_NONE) {
            creact_event e = pointerAt(CREACT_EVENT_POINTER_DOWN, x, y);
            e.data.pointer.modifiers = mods;
            e.timestamp_ns = uint64_t(clock * 1.0e6);
            h.send(e);
        }

        void middleClick(float x, float y = 12.0f) {
            h.send(pointerAt(CREACT_EVENT_POINTER_DOWN, x, y, CREACT_POINTER_BUTTON_MIDDLE));
            h.send(pointerAt(CREACT_EVENT_POINTER_UP, x, y, CREACT_POINTER_BUTTON_MIDDLE));
        }

        void release(float x, float y) {
            creact_event e = pointerAt(CREACT_EVENT_POINTER_UP, x, y);
            e.timestamp_ns = uint64_t(clock * 1.0e6);
            h.send(e);
        }

        void click(float x, float y = 12.0f, uint16_t mods = CREACT_KMOD_NONE) {
            press(x, y, mods);
            release(x, y);
        }

        void drag(float x, float y = 12.0f) {
            h.send(pointerMove(x, y));
            h.tick();
        }

        std::string lastChange() const { return h.lastJson(field->handle, "change"); }

        std::string lastSelect() const { return h.lastJson(field->handle, "select"); }

        void preventOn(const char *type) {
            const std::string script = "__cr_input.subscribe(function (h, json) {"
                                       "  return JSON.parse(json).type === '" +
                                       std::string(type) +
                                       "' ? 2 : 0;"
                                       "});";
            std::string err;
            REQUIRE(h.js->evalBundle(script, "<prevent>", &err));
        }
    };
}

#endif
