#include "router_harness.h"
#include "string_search.h"
#include "touch_page_fixture.h"

#include "input/router/gesture.h"
#include "layout/scroll_state.h"

#include <doctest/doctest.h>

#include <cstdint>

namespace creact::test {
    namespace {
        void panUpward(TouchPage &p) {
            p.touch(CREACT_EVENT_TOUCH_DOWN, 50, 80, 0);
            p.touch(CREACT_EVENT_TOUCH_MOVE, 50, 70, 10);
            p.touch(CREACT_EVENT_TOUCH_MOVE, 50, 40, 20);
        }
    }

    TEST_CASE("gestures: a touch within the slop is a tap: click, no pointerCancel, no scroll") {
        TouchPage p;
        p.touch(CREACT_EVENT_TOUCH_DOWN, 50, 50, 0);
        p.touch(CREACT_EVENT_TOUCH_MOVE, 54, 53, 10);
        p.touch(CREACT_EVENT_TOUCH_UP, 54, 53, 20);

        CHECK(p.h.saw(p.content->handle, "click"));
        CHECK_FALSE(p.h.saw(p.content->handle, "pointerCancel"));
        CHECK(p.scroller->layout.scrollY == 0.0f);
    }

    TEST_CASE("gestures: dragging past the slop pans the scroller 1:1, cancels the press and never clicks") {
        TouchPage p;
        p.touch(CREACT_EVENT_TOUCH_DOWN, 50, 80, 0);
        p.touch(CREACT_EVENT_TOUCH_MOVE, 50, 70, 10);
        CHECK(p.h.count(p.content->handle, "pointerCancel") == 1);
        CHECK(p.scroller->layout.scrollY == doctest::Approx(2.0f));

        p.h.clear();
        p.touch(CREACT_EVENT_TOUCH_MOVE, 50, 40, 20);
        CHECK(p.scroller->layout.scrollY == doctest::Approx(32.0f));
        CHECK_FALSE(p.h.saw(p.content->handle, "pointerMove"));

        p.touch(CREACT_EVENT_TOUCH_UP, 50, 40, 200);
        CHECK_FALSE(p.h.saw(p.content->handle, "click"));
        CHECK_FALSE(p.h.saw(p.content->handle, "pointerUp"));
        CHECK(p.scroller->layout.scrollVelocity == 0.0f);
    }

    TEST_CASE("gestures: a second finger landing during a pan neither moves the scroller nor takes over the pan") {
        TouchPage p;
        panUpward(p);
        REQUIRE(p.scroller->layout.scrollY == doctest::Approx(32.0f));
        p.h.clear();

        p.h.send(touchAt(CREACT_EVENT_TOUCH_DOWN, 150, 90, 8));
        p.h.send(touchAt(CREACT_EVENT_TOUCH_MOVE, 150, 85, 8));
        CHECK(p.scroller->layout.scrollY == doctest::Approx(32.0f));

        p.touch(CREACT_EVENT_TOUCH_MOVE, 50, 30, 50);
        CHECK(p.scroller->layout.scrollY == doctest::Approx(42.0f));

        p.h.send(touchAt(CREACT_EVENT_TOUCH_UP, 150, 85, 8));
        p.touch(CREACT_EVENT_TOUCH_MOVE, 50, 20, 60);
        CHECK(p.scroller->layout.scrollY == doctest::Approx(52.0f));
        CHECK_FALSE(p.h.saw(p.content->handle, "pointerDown"));
    }

    TEST_CASE("gestures: a quick swipe flings with the finger's velocity, decays and emits scroll events") {
        TouchPage p;
        p.touch(CREACT_EVENT_TOUCH_DOWN, 50, 90, 0);
        for (int i = 1; i <= 5; ++i) p.touch(CREACT_EVENT_TOUCH_MOVE, 50, 90.0f - 15.0f * float(i), uint64_t(i) * 10);
        p.touch(CREACT_EVENT_TOUCH_UP, 50, 15, 55);

        CHECK(p.scroller->layout.scrollVelocity == doctest::Approx(1500.0f).epsilon(0.05));
        const float liftedAt = p.scroller->layout.scrollY;

        p.h.tick();
        p.h.clear();
        p.h.tree.layout.tickScrollMomentum(1.0f / 60.0f);
        p.h.tick();
        CHECK(p.h.count(p.scroller->handle, "scroll") == 1);

        p.settle();
        CHECK(p.scroller->layout.scrollVelocity == 0.0f);
        CHECK(p.scroller->layout.scrollY - liftedAt == doctest::Approx(375.0f).epsilon(0.1));
    }

    TEST_CASE("gestures: a touch on a flinging scroller catches it and is no tap") {
        TouchPage p;
        p.scroller->layout.scrollY = 100.0f;
        p.scroller->layout.scrollVelocity = 2000.0f;
        p.touch(CREACT_EVENT_TOUCH_DOWN, 50, 50, 0);
        CHECK(p.scroller->layout.scrollVelocity == 0.0f);

        p.touch(CREACT_EVENT_TOUCH_UP, 50, 50, 30);
        CHECK_FALSE(p.h.saw(p.content->handle, "click"));
        CHECK(p.h.saw(p.content->handle, "pointerUp"));
    }

    TEST_CASE("gestures: a long press sends contextMenu as touch, and the release does not click") {
        TouchPage p;
        p.conventions.longPressMs = 200;
        p.touch(CREACT_EVENT_TOUCH_DOWN, 50, 50, 0);
        p.clockMs += 199.0;
        p.h.tick();
        CHECK_FALSE(p.h.saw(p.content->handle, "contextMenu"));

        p.clockMs += 1.0;
        p.h.tick();
        REQUIRE(p.h.count(p.content->handle, "contextMenu") == 1);
        CHECK(contains(p.h.lastJson(p.content->handle, "contextMenu"), "\"pointerType\":\"touch\""));
        p.h.tick();
        CHECK(p.h.count(p.content->handle, "contextMenu") == 1);

        p.touch(CREACT_EVENT_TOUCH_UP, 50, 50, 600);
        CHECK_FALSE(p.h.saw(p.content->handle, "click"));
    }

    TEST_CASE("gestures: touch-action none keeps the drag with the page: pointer moves, no pan, no click") {
        TouchPage p;
        p.h.tree.props(p.content, R"({"touchAction":"none"})");
        p.touch(CREACT_EVENT_TOUCH_DOWN, 50, 80, 0);
        p.h.clear();
        p.touch(CREACT_EVENT_TOUCH_MOVE, 50, 40, 10);
        p.h.tick();

        CHECK(p.scroller->layout.scrollY == 0.0f);
        CHECK(p.h.saw(p.content->handle, "pointerMove"));
        CHECK_FALSE(p.h.saw(p.content->handle, "pointerCancel"));

        p.touch(CREACT_EVENT_TOUCH_UP, 50, 40, 20);
        CHECK(p.h.saw(p.content->handle, "pointerUp"));
        CHECK_FALSE(p.h.saw(p.content->handle, "click"));
    }

    TEST_CASE("gestures: touch-action pan-x on an ancestor stops vertical pans; manipulation allows them") {
        TouchPage p;
        p.h.tree.props(p.scroller, R"({"touchAction":"pan-x"})");
        p.touch(CREACT_EVENT_TOUCH_DOWN, 50, 80, 0);
        p.touch(CREACT_EVENT_TOUCH_MOVE, 50, 40, 10);
        CHECK(p.scroller->layout.scrollY == 0.0f);
        p.touch(CREACT_EVENT_TOUCH_UP, 50, 40, 20);

        p.h.tree.props(p.scroller, R"({"touchAction":"manipulation"})");
        CHECK(effectiveTouchAction(p.content) == TouchAction::Manipulation);
        p.touch(CREACT_EVENT_TOUCH_DOWN, 50, 80, 100);
        p.touch(CREACT_EVENT_TOUCH_MOVE, 50, 40, 110);
        CHECK(p.scroller->layout.scrollY > 0.0f);
    }

    TEST_CASE("gestures: the velocity tracker ignores samples outside its window and a rest before lifting") {
        VelocityTracker v;
        v.add(0.0, 0.0f, 0.0f);
        v.add(500.0, 0.0f, 900.0f);
        for (int i = 0; i <= 5; ++i) v.add(1000.0 + 10.0 * i, 0.0f, 100.0f + 10.0f * float(i));

        const Velocity moving = v.velocity(1055.0);
        CHECK(moving.x == doctest::Approx(0.0f));
        CHECK(moving.y == doctest::Approx(1000.0f));

        CHECK(v.velocity(1200.0).y == 0.0f);
    }
}
