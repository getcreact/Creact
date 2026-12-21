#include "router_harness.h"

#include <string>

namespace creact::test {
    namespace {
        struct RedrawLedger {
            InputRouter &router;
            bool needsRedraw = true;

            explicit RedrawLedger(InputRouter &r) : router(r) {}

            void deliver(const creact_event &ev) { router.handleEvent(ev, 400, 300, 400, 300); }

            void tick() {
                router.tick(1.0f / 60.0f, 400.0f, 300.0f);
                if (router.takeVisualDirty()) needsRedraw = true;
            }

            void rendered() { needsRedraw = false; }

            void settled() {
                tick();
                rendered();
            }
        };

        void addRedBox(LayoutTree &f, const char *size) {
            f.add(f.root, std::string("{") + size + R"(,"backgroundColor":"#ff0000"})");
            f.settle(400.0f, 300.0f);
        }

        creact_event wheelDown(float x, float y) {
            creact_event wheel{};
            wheel.type = CREACT_EVENT_SCROLL;
            wheel.data.scroll.x = x;
            wheel.data.scroll.y = y;
            wheel.data.scroll.delta_y = -1.0f;

            return wheel;
        }
    }

    TEST_CASE("redraw input: only router-owned motion types opt out of the blanket redraw") {
        CHECK(InputRouter::reportsVisualChange(CREACT_EVENT_POINTER_MOVE));
        CHECK(InputRouter::reportsVisualChange(CREACT_EVENT_GAMEPAD_AXIS));
        CHECK(InputRouter::reportsVisualChange(CREACT_EVENT_SCROLL));

        CHECK_FALSE(InputRouter::reportsVisualChange(CREACT_EVENT_WINDOW_RESIZED));
        CHECK_FALSE(InputRouter::reportsVisualChange(CREACT_EVENT_WINDOW_SCALE_CHANGED));
        CHECK_FALSE(InputRouter::reportsVisualChange(CREACT_EVENT_WINDOW_EXPOSED));
        CHECK_FALSE(InputRouter::reportsVisualChange(CREACT_EVENT_WINDOW_DISPLAY_CHANGED));
        CHECK_FALSE(InputRouter::reportsVisualChange(CREACT_EVENT_APP_FOREGROUND));
        CHECK_FALSE(InputRouter::reportsVisualChange(CREACT_EVENT_APP_DID_RESUME));
        CHECK_FALSE(InputRouter::reportsVisualChange(CREACT_EVENT_POINTER_DOWN));
        CHECK_FALSE(InputRouter::reportsVisualChange(CREACT_EVENT_POINTER_UP));
        CHECK_FALSE(InputRouter::reportsVisualChange(CREACT_EVENT_TOUCH_MOVE));
        CHECK_FALSE(InputRouter::reportsVisualChange(CREACT_EVENT_KEY_DOWN));
        CHECK_FALSE(InputRouter::reportsVisualChange(CREACT_EVENT_GAMEPAD_BUTTON_DOWN));
        CHECK_FALSE(InputRouter::reportsVisualChange(CREACT_EVENT_TEXT_INPUT));
    }

    TEST_CASE("redraw input: a wheel over nothing scrollable owes no frame") {
        LayoutTree f;
        f.add(f.root, R"({"width":200,"height":100})");
        f.settle(400.0f, 300.0f);

        InputRouter router(nullptr);
        router.setTreeRoot(f.root);
        RedrawLedger host(router);
        host.settled();

        host.deliver(wheelDown(50.0f, 50.0f));
        host.tick();

        CHECK_FALSE(host.needsRedraw);
    }

    TEST_CASE("redraw input: an idle gamepad's axis jitter never owes a frame") {
        LayoutTree f;
        addRedBox(f, R"("width":100,"height":100)");

        InputRouter router(nullptr);
        router.setTreeRoot(f.root);
        RedrawLedger host(router);
        host.settled();

        for (int i = 0; i < 240; ++i) {
            const int jitter = (i % 2 == 0) ? 1200 : -900;
            host.deliver(gamepadAxis(CREACT_GAMEPAD_AXIS_LEFTX, jitter));
            host.deliver(gamepadAxis(CREACT_GAMEPAD_AXIS_LEFTY, -jitter));
            host.deliver(gamepadAxis(CREACT_GAMEPAD_AXIS_RIGHTY, jitter));
            host.tick();
            REQUIRE_FALSE(host.needsRedraw);
        }
    }

    TEST_CASE("redraw input: a stick past the dead zone owes frames only while the cursor moves") {
        LayoutTree f;
        addRedBox(f, R"("width":400,"height":300)");

        InputRouter router(nullptr);
        router.setTreeRoot(f.root);
        RedrawLedger host(router);
        host.settled();

        host.deliver(gamepadAxis(CREACT_GAMEPAD_AXIS_LEFTX, 32767));
        host.tick();
        CHECK(host.needsRedraw);
        CHECK(router.cursorVisible());

        host.rendered();
        host.deliver(gamepadAxis(CREACT_GAMEPAD_AXIS_LEFTX, 32767));
        host.tick();
        CHECK(host.needsRedraw);

        host.deliver(gamepadAxis(CREACT_GAMEPAD_AXIS_LEFTX, 0));
        host.settled();

        for (int i = 0; i < 120; ++i) {
            host.deliver(gamepadAxis(CREACT_GAMEPAD_AXIS_LEFTX, 0));
            host.tick();
            REQUIRE_FALSE(host.needsRedraw);
        }
    }

    TEST_CASE("redraw input: a pointer move that changes hover owes a frame, one that does not is free") {
        LayoutTree f;
        addRedBox(f, R"("width":100,"height":100)");

        InputRouter router(nullptr);
        router.setTreeRoot(f.root);
        RedrawLedger host(router);
        host.settled();

        host.deliver(pointerMove(50.0f, 50.0f));
        host.tick();
        CHECK(host.needsRedraw);

        host.rendered();
        host.deliver(pointerMove(55.0f, 55.0f));
        host.tick();
        CHECK_FALSE(host.needsRedraw);

        host.deliver(pointerMove(350.0f, 250.0f));
        host.tick();
        CHECK(host.needsRedraw);
    }
}
