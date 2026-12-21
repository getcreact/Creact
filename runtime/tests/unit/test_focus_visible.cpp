#include "router_harness.h"

#include <doctest/doctest.h>

#include <string>

namespace creact::test {
    namespace {
        struct FocusHarness {
            RouterHarness h;
            PrimitiveNode *button = nullptr;
            PrimitiveNode *other = nullptr;
            PrimitiveNode *field = nullptr;

            FocusHarness() {
                button = h.tree.add(h.tree.root,
                                    R"({"position":"absolute","left":0,"top":0,"width":50,"height":20,"tabIndex":0})");
                other = h.tree.add(h.tree.root,
                                   R"({"position":"absolute","left":0,"top":40,"width":50,"height":20,"tabIndex":0})");
                field = h.tree.add(h.tree.root, R"({"position":"absolute","left":0,"top":80,"width":50,"height":20})",
                                   PrimitiveType::TextInput);
                h.tree.settle();
            }

            void press(const char *key) {
                h.send(keyEvent(CREACT_EVENT_KEY_DOWN, key));
                h.send(keyEvent(CREACT_EVENT_KEY_UP, key));
            }

            void click(float x, float y) {
                h.send(pointerAt(CREACT_EVENT_POINTER_DOWN, x, y));
                h.send(pointerAt(CREACT_EVENT_POINTER_UP, x, y));
            }

            bool focusEventVisible(const PrimitiveNode *node) const {
                return h.lastJson(node->handle, "focus").find("\"focusVisible\":true") != std::string::npos;
            }
        };
    }

    TEST_CASE("focus visible: Tab focus shows the ring and says so in the focus event") {
        FocusHarness f;
        f.press("Tab");
        REQUIRE(f.h.saw(f.button->handle, "focus"));
        CHECK(f.button->paint.focusVisible);
        CHECK(f.focusEventVisible(f.button));

        f.press("Tab");
        CHECK_FALSE(f.button->paint.focusVisible);
        CHECK(f.other->paint.focusVisible);
    }

    TEST_CASE("focus visible: a click focuses without the ring, except on text fields") {
        FocusHarness f;
        f.click(10.0f, 10.0f);
        REQUIRE(f.h.saw(f.button->handle, "focus"));
        CHECK_FALSE(f.button->paint.focusVisible);
        CHECK_FALSE(f.focusEventVisible(f.button));

        f.click(10.0f, 90.0f);
        REQUIRE(f.h.saw(f.field->handle, "focus"));
        CHECK(f.field->paint.focusVisible);
        CHECK_FALSE(f.button->paint.focusVisible);
    }

    TEST_CASE("focus visible: programmatic focus follows the last input modality") {
        FocusHarness f;
        f.h.router->setFocus(f.button);
        CHECK_FALSE(f.button->paint.focusVisible);

        f.press("Shift");
        f.h.router->setFocus(f.other);
        CHECK(f.other->paint.focusVisible);

        f.click(10.0f, 200.0f);
        f.h.router->setFocus(f.button);
        CHECK_FALSE(f.button->paint.focusVisible);
    }
}
