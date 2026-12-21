#include "event_builders.h"
#include "router_harness.h"

#include "creact/creact_event.h"

#include <doctest/doctest.h>

#include <initializer_list>
#include <utility>

namespace creact::test {
    namespace {
        constexpr int kStickFull = 32767;
        constexpr float kStickStep = 1400.0f / 60.0f;

        void nudgeVirtualCursor(RouterHarness &h) {
            h.send(gamepadAxis(CREACT_GAMEPAD_AXIS_LEFTX, 20000));
            h.tick();
            h.send(gamepadAxis(CREACT_GAMEPAD_AXIS_LEFTX, 0));
            h.tick();
        }

        PrimitiveNode *showCursorOverFullPad(RouterHarness &h) {
            PrimitiveNode *pad = h.tree.add(h.tree.root, R"({"width":400,"height":300})");
            h.tree.settle();
            nudgeVirtualCursor(h);

            return pad;
        }

        struct StickScroll {
            RouterHarness h;

            void hoverCorner() {
                h.send(pointerMove(10.0f, 10.0f));
                h.tick();
            }

            void push(std::initializer_list<std::pair<int, int>> axes) {
                for (const auto &[axis, value]: axes) h.send(gamepadAxis(axis, value));
                h.tick();
            }
        };
    }

    TEST_CASE("router gamepad: a confirm pressed as a pointer is released as a pointer after the cursor hides") {
        RouterHarness h;
        PrimitiveNode *pad = showCursorOverFullPad(h);
        REQUIRE(h.router->cursorVisible());

        h.send(gamepadButton(CREACT_EVENT_GAMEPAD_BUTTON_DOWN, CREACT_GAMEPAD_BUTTON_SOUTH));
        REQUIRE(h.saw(pad->handle, "pointerDown"));

        h.send(pointerMove(10.0f, 10.0f));
        REQUIRE_FALSE(h.router->cursorVisible());
        h.send(gamepadButton(CREACT_EVENT_GAMEPAD_BUTTON_UP, CREACT_GAMEPAD_BUTTON_SOUTH));

        CHECK(h.saw(pad->handle, "pointerUp"));
        CHECK_FALSE(h.saw(pad->handle, "keyUp"));
    }

    TEST_CASE("router gamepad: a mouse click still lands after a gamepad is removed mid-confirm") {
        RouterHarness h;
        PrimitiveNode *pad = showCursorOverFullPad(h);
        REQUIRE(h.router->cursorVisible());
        h.send(gamepadButton(CREACT_EVENT_GAMEPAD_BUTTON_DOWN, CREACT_GAMEPAD_BUTTON_SOUTH));
        h.send(bareEvent(CREACT_EVENT_GAMEPAD_REMOVED));
        h.clear();

        h.send(pointerAt(CREACT_EVENT_POINTER_DOWN, 10.0f, 10.0f));
        h.send(pointerAt(CREACT_EVENT_POINTER_UP, 10.0f, 10.0f));

        CHECK(h.saw(pad->handle, "pointerDown"));
        CHECK(h.saw(pad->handle, "click"));
    }

    TEST_CASE("router gamepad: a confirm does not replay a mouse move the virtual cursor superseded") {
        RouterHarness h;
        PrimitiveNode *corner = h.tree.add(h.tree.root, R"({"width":100,"height":100})");
        h.tree.add(h.tree.root, R"({"width":400,"height":200})");
        h.tree.settle();
        h.send(pointerMove(10.0f, 10.0f));
        nudgeVirtualCursor(h);
        REQUIRE(h.router->cursorVisible());
        h.clear();

        h.send(gamepadButton(CREACT_EVENT_GAMEPAD_BUTTON_DOWN, CREACT_GAMEPAD_BUTTON_SOUTH));

        CHECK_FALSE(h.sawAnything(corner->handle));
    }

    TEST_CASE("router gamepad: the right stick scrolls the hovered scroller on both axes, a centred stick does nothing") {
        StickScroll s;
        PrimitiveNode *scroller = s.h.tree.add(s.h.tree.root, R"({"width":200,"height":100,"overflow":"scroll"})");
        s.h.tree.add(scroller, R"({"width":400,"height":400,"flexShrink":0})");
        s.h.tree.settle();
        s.hoverCorner();

        s.push({{CREACT_GAMEPAD_AXIS_RIGHTY, 5000}});
        CHECK(scroller->layout.scrollY == 0.0f);

        s.push({{CREACT_GAMEPAD_AXIS_RIGHTY, kStickFull}});
        CHECK(scroller->layout.scrollY == doctest::Approx(kStickStep));
        CHECK(scroller->layout.scrollX == 0.0f);

        s.push({{CREACT_GAMEPAD_AXIS_RIGHTY, 0}, {CREACT_GAMEPAD_AXIS_RIGHTX, kStickFull}});
        CHECK(scroller->layout.scrollY == doctest::Approx(kStickStep));
        CHECK(scroller->layout.scrollX == doctest::Approx(kStickStep));
    }

    TEST_CASE("router gamepad: a diagonal right stick does not leak an axis stopped by overscroll-behavior to the ancestor") {
        StickScroll s;
        PrimitiveNode *outer = s.h.tree.add(s.h.tree.root, R"({"width":200,"height":200,"overflow":"scroll"})");
        PrimitiveNode *inner = s.h.tree.add(
            outer,
            R"({"width":150,"height":100,"flexShrink":0,"overflow":"scroll","overflowX":"hidden","overscrollBehaviorY":"contain"})");
        s.h.tree.add(inner, R"({"height":300,"flexShrink":0})");
        s.h.tree.add(outer, R"({"width":400,"height":400,"flexShrink":0})");
        s.h.tree.settle();
        inner->layout.scrollY = 200.0f;
        s.hoverCorner();

        s.push({{CREACT_GAMEPAD_AXIS_RIGHTX, kStickFull}, {CREACT_GAMEPAD_AXIS_RIGHTY, kStickFull}});

        CHECK(outer->layout.scrollX == doctest::Approx(kStickStep));
        CHECK(outer->layout.scrollY == 0.0f);
        CHECK(inner->layout.scrollY == doctest::Approx(200.0f));
    }

    TEST_CASE("router gamepad: a d-pad press under the virtual cursor focuses the focusable ancestor of the hovered node") {
        RouterHarness h;
        PrimitiveNode *button = h.tree.add(h.tree.root, R"({"width":400,"height":300,"role":"button"})");
        PrimitiveNode *label = h.tree.add(button, R"({"width":400,"height":300})");
        h.tree.settle();
        nudgeVirtualCursor(h);
        REQUIRE(h.router->cursorVisible());

        h.send(gamepadButton(CREACT_EVENT_GAMEPAD_BUTTON_DOWN, CREACT_GAMEPAD_BUTTON_DPAD_DOWN));

        CHECK(h.saw(button->handle, "focus"));
        CHECK_FALSE(h.saw(label->handle, "focus"));
    }
}
