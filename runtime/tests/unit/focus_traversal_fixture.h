#ifndef CREACT_TESTS_UNIT_FOCUS_TRAVERSAL_FIXTURE_H
#define CREACT_TESTS_UNIT_FOCUS_TRAVERSAL_FIXTURE_H

#include "router_harness.h"

#include <cstdint>
#include <string>
#include <vector>

namespace creact::test {
    struct TabForm {
        RouterHarness h;
        std::vector<creact::TextInputArea> textInput;

        TabForm() {
            h.router->setTextInputSink([this](const creact::TextInputArea &a) { textInput.push_back(a); });
        }

        creact::PrimitiveNode *field(creact::PrimitiveNode *parent = nullptr, const char *extra = "") {
            return h.tree.add(parent ? parent : h.tree.root, std::string(R"({"width":100,"height":20)") + extra + "}",
                              creact::PrimitiveType::TextInput);
        }

        creact::PrimitiveNode *box(creact::PrimitiveNode *parent, const char *json) {
            return h.tree.add(parent ? parent : h.tree.root, json);
        }

        bool tab(uint16_t modifiers = CREACT_KMOD_NONE) {
            const bool handled = h.send(keyEvent(CREACT_EVENT_KEY_DOWN, "Tab", modifiers));
            h.send(keyEvent(CREACT_EVENT_KEY_UP, "Tab", modifiers));

            return handled;
        }

        bool shiftTab() { return tab(CREACT_KMOD_SHIFT); }

        uint32_t focusedHandle() {
            h.clear();
            h.send(keyEvent(CREACT_EVENT_KEY_DOWN, "X", CREACT_KMOD_NONE));
            const uint32_t target = firstKeyDownHandle();
            h.send(keyEvent(CREACT_EVENT_KEY_UP, "X", CREACT_KMOD_NONE));
            h.clear();

            return target;
        }

        uint32_t firstKeyDownHandle() const {
            for (const auto &c: h.driver.setPropsCalls) {
                if (c.json.find(RouterHarness::typeNeedle("keyDown")) != std::string::npos) return c.handle;
            }

            return 0;
        }
    };
}

#endif
