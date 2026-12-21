#include "router_harness.h"
#include "touch_page_fixture.h"

#include "layout/scroll_extent.h"

#include <doctest/doctest.h>

#include <cmath>
#include <cstdint>

namespace creact::test {
    namespace {
        void pullDownFromTop(TouchPage &p) {
            p.touch(CREACT_EVENT_TOUCH_DOWN, 50, 20, 0);
            p.touch(CREACT_EVENT_TOUCH_MOVE, 50, 80, 10);
        }

        void flingTowardsTheEnd(TouchPage &p) {
            p.touch(CREACT_EVENT_TOUCH_DOWN, 50, 90, 0);
            for (int i = 1; i <= 4; ++i)
                p.touch(CREACT_EVENT_TOUCH_MOVE, 50, 90.0f - 20.0f * float(i), uint64_t(i) * 10);
            p.touch(CREACT_EVENT_TOUCH_UP, 50, 10, 45);
        }

        float furthestScrollWhileSettling(TouchPage &p) {
            float furthest = 0.0f;
            for (int i = 0; i < 600; ++i) {
                p.h.tree.layout.tickScrollMomentum(1.0f / 60.0f);
                furthest = std::fmax(furthest, p.scroller->layout.scrollY);
            }

            return furthest;
        }
    }

    TEST_CASE("touch overscroll: Windows and the browser default stop a pan at the edge") {
        for (const auto profile: {CREACT_SCROLL_PROFILE_WINDOWS, CREACT_SCROLL_PROFILE_DEFAULT}) {
            CAPTURE(int(profile));
            TouchPage p(profile);
            pullDownFromTop(p);
            CHECK(p.scroller->layout.scrollY == 0.0f);
            CHECK(p.h.saw(p.content->handle, "pointerCancel"));
        }
    }

    TEST_CASE("touch overscroll: iOS rubber-bands a pan past the edge and springs back after the lift") {
        TouchPage ios(CREACT_SCROLL_PROFILE_IOS);
        pullDownFromTop(ios);
        const float pulled = ios.scroller->layout.scrollY;
        CHECK(pulled < -5.0f);
        CHECK(pulled > -50.0f);

        ios.settle(3);
        CHECK(ios.scroller->layout.scrollY == pulled);

        ios.touch(CREACT_EVENT_TOUCH_UP, 50, 80, 300);
        ios.settle();
        CHECK(ios.scroller->layout.scrollY == doctest::Approx(0.0f));
        CHECK_FALSE(ios.scroller->scroll.motion().elasticY);
    }

    TEST_CASE("touch overscroll: overscroll-behavior none turns the iOS rubber band off; Android stops at the edge") {
        TouchPage ios(CREACT_SCROLL_PROFILE_IOS, R"(,"overscrollBehavior":"none")");
        pullDownFromTop(ios);
        CHECK(ios.scroller->layout.scrollY == 0.0f);

        TouchPage android(CREACT_SCROLL_PROFILE_ANDROID);
        pullDownFromTop(android);
        CHECK(android.scroller->layout.scrollY == 0.0f);
    }

    TEST_CASE("touch overscroll: a fling past the end clamps on Windows and bounces on iOS") {
        for (const auto profile: {CREACT_SCROLL_PROFILE_WINDOWS, CREACT_SCROLL_PROFILE_IOS}) {
            CAPTURE(int(profile));
            TouchPage p(profile);
            p.scroller->layout.scrollY = maxScrollY(p.scroller) - 50.0f;
            flingTowardsTheEnd(p);

            const float furthest = furthestScrollWhileSettling(p);
            const float max = maxScrollY(p.scroller);
            if (profile == CREACT_SCROLL_PROFILE_WINDOWS) CHECK(furthest == doctest::Approx(max));
            else CHECK(furthest > max + 1.0f);

            CHECK(p.scroller->layout.scrollY == doctest::Approx(max));
        }
    }
}
