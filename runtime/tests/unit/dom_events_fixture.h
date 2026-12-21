#ifndef CREACT_TESTS_UNIT_DOM_EVENTS_FIXTURE_H
#define CREACT_TESTS_UNIT_DOM_EVENTS_FIXTURE_H

#include <doctest/doctest.h>

#include "event_builders.h"
#include "router_harness.h"

#include "render/primitive_node.h"

#include <cstdint>
#include <initializer_list>
#include <string>

namespace creact::test {
    inline void press(RouterHarness &h, const char *name, uint16_t modifiers = CREACT_KMOD_NONE) {
        h.send(keyEvent(CREACT_EVENT_KEY_DOWN, name, modifiers));
        h.send(keyEvent(CREACT_EVENT_KEY_UP, name, modifiers));
    }

    inline void click(RouterHarness &h, float x, float y, int button = CREACT_POINTER_BUTTON_PRIMARY, uint64_t ns = 0) {
        creact_event down = pointerAt(CREACT_EVENT_POINTER_DOWN, x, y, button);
        down.timestamp_ns = ns;
        creact_event up = pointerAt(CREACT_EVENT_POINTER_UP, x, y, button);
        up.timestamp_ns = ns + 1000000;
        h.send(down);
        h.send(up);
    }

    inline void preventWhere(RouterHarness &h, const char *type, const std::string &needle = "") {
        const std::string script = "__cr_input.subscribe(function (h, json) {"
                                   "  var e = JSON.parse(json);"
                                   "  return e.type === '" +
                                   std::string(type) + "' && json.indexOf('" + needle +
                                   "') >= 0 ? 2 : 0;"
                                   "});";
        std::string err;
        REQUIRE(h.js->evalBundle(script, "<prevent>", &err));
    }

    inline std::string pathOf(std::initializer_list<const creact::PrimitiveNode *> nodes) {
        std::string out = "\"path\":[";
        bool first = true;
        for (const creact::PrimitiveNode *n: nodes) {
            if (!first) out += ',';

            out += std::to_string(n->handle);
            first = false;
        }

        return out + "]";
    }

    struct Page {
        RouterHarness h;
        creact::PrimitiveNode *outer = nullptr;
        creact::PrimitiveNode *inner = nullptr;
        creact::PrimitiveNode *button = nullptr;
        creact::PrimitiveNode *field = nullptr;

        Page() {
            outer = h.tree.add(h.tree.root, R"({"position":"absolute","left":0,"top":0,"width":200,"height":100})");
            inner = h.tree.add(outer, R"({"position":"absolute","left":0,"top":0,"width":50,"height":50})");
            button = h.tree.add(h.tree.root,
                                R"({"position":"absolute","left":0,"top":120,"width":80,"height":30,"role":"button"})");
            field = h.tree.add(h.tree.root, R"({"position":"absolute","left":0,"top":160,"width":100,"height":30})",
                               creact::PrimitiveType::TextInput);
            h.tree.settle();
        }

        float buttonY() const { return button->layout.y + 5.0f; }

        float fieldY() const { return field->layout.y + 5.0f; }
    };

    struct ScrollPage {
        RouterHarness h;
        creact::PrimitiveNode *scroller = nullptr;
        creact::PrimitiveNode *spacer = nullptr;
        creact::PrimitiveNode *below = nullptr;

        ScrollPage() {
            scroller = h.tree.add(
                h.tree.root,
                R"({"position":"absolute","left":0,"top":0,"width":200,"height":100,"overflow":"scroll"})");
            spacer = h.tree.add(scroller, R"({"position":"absolute","left":0,"top":0,"width":200,"height":300})");
            below = h.tree.add(scroller,
                               R"({"position":"absolute","left":0,"top":300,"width":80,"height":30,"role":"button"})");
            h.tree.settle();
        }
    };
}

#endif
