#include <doctest/doctest.h>

#include "layout_fixture.h"
#include "scroller_builders.h"

#include "layout/scroll_extent.h"
#include "layout/scroll_physics.h"

#include <cmath>

namespace creact::test {
    namespace {
        PrimitiveNode *tallScroller(LayoutTree &t) {
            PrimitiveNode *s = t.add(t.root, kScroller);
            t.add(s, R"({"height":2000,"flexShrink":0})");
            t.settle();

            return s;
        }

        PlatformConventions withProfile(creact_scroll_profile profile) {
            PlatformConventions c;
            c.scrollProfile = profile;

            return c;
        }
    }

    TEST_CASE("scroll physics: each profile picks its wheel, rubber band and fling feel") {
        const ScrollPhysics web = scrollPhysicsFor(nullptr);
        CHECK(web.wheel == ScrollPhysics::Wheel::Animate);
        CHECK_FALSE(web.elasticTouch);
        CHECK_FALSE(web.elasticPrecise);

        PlatformConventions c = withProfile(CREACT_SCROLL_PROFILE_WINDOWS);
        CHECK_FALSE(scrollPhysicsFor(&c).elasticTouch);
        CHECK(scrollPhysicsFor(&c).wheel == ScrollPhysics::Wheel::Animate);

        c = withProfile(CREACT_SCROLL_PROFILE_MACOS);
        CHECK(scrollPhysicsFor(&c).elasticPrecise);
        CHECK(scrollPhysicsFor(&c).wheel == ScrollPhysics::Wheel::Jump);

        c = withProfile(CREACT_SCROLL_PROFILE_GTK);
        CHECK(scrollPhysicsFor(&c).wheel == ScrollPhysics::Wheel::Jump);
        CHECK_FALSE(scrollPhysicsFor(&c).elasticTouch);

        c = withProfile(CREACT_SCROLL_PROFILE_ANDROID);
        CHECK_FALSE(scrollPhysicsFor(&c).elasticTouch);
        CHECK(scrollPhysicsFor(&c).friction == doctest::Approx(2.5f));

        c = withProfile(CREACT_SCROLL_PROFILE_IOS);
        CHECK(scrollPhysicsFor(&c).elasticTouch);
        CHECK(scrollPhysicsFor(&c).friction == doctest::Approx(2.0f));

        c = withProfile(CREACT_SCROLL_PROFILE_WINDOWS);
        c.reducedMotion = true;
        c.scrollbarStyle = CREACT_SCROLLBAR_OVERLAY;
        CHECK(scrollPhysicsFor(&c).wheel == ScrollPhysics::Wheel::Jump);
        CHECK(scrollPhysicsFor(&c).overlayScrollbars);
    }

    TEST_CASE("scroll physics: a smooth scroll eases in and out over a distance-dependent duration") {
        LayoutTree t;
        PrimitiveNode *s = tallScroller(t);
        CHECK(smoothScrollDuration(10.0f) == doctest::Approx(0.15f));
        CHECK(smoothScrollDuration(1e6f) == doctest::Approx(0.5f));
        CHECK(smoothScrollDuration(1000.0f) > smoothScrollDuration(100.0f));

        smoothScrollTo(s, NAN, 1000.0f, scrollPhysicsFor(nullptr));
        const float duration = smoothScrollDuration(1000.0f);
        CHECK(scrollDestinationY(s) == doctest::Approx(1000.0f));
        t.layout.tickScrollMomentum(duration * 0.25f);
        const float quarter = s->layout.scrollY;
        t.layout.tickScrollMomentum(duration * 0.25f);
        CHECK(s->layout.scrollY == doctest::Approx(500.0f).epsilon(0.01));
        CHECK(quarter < 250.0f);
        t.layout.tickScrollMomentum(duration * 0.5f);
        CHECK(s->layout.scrollY == doctest::Approx(1000.0f));
        CHECK_FALSE(s->scroll.motion().animY.active);
        CHECK_FALSE(t.layout.tickScrollMomentum(1.0f / 60.0f));
    }

    TEST_CASE("scroll physics: reduced motion makes a smooth scroll jump") {
        LayoutTree t;
        PrimitiveNode *s = tallScroller(t);
        PlatformConventions c;
        c.reducedMotion = true;

        smoothScrollTo(s, NAN, 300.0f, scrollPhysicsFor(&c));

        CHECK(s->layout.scrollY == doctest::Approx(300.0f));
        CHECK_FALSE(s->scroll.motion().animY.active);
    }

    TEST_CASE("scroll physics: animated steps retarget from their destination and stop at the end") {
        LayoutTree t;
        PrimitiveNode *s = tallScroller(t);
        s->layout.scrollY = 300.0f;
        const ScrollPhysics web = scrollPhysicsFor(nullptr);

        animateScrollBy(s, 0.0f, 100.0f, web);
        animateScrollBy(s, 0.0f, 100.0f, web);
        CHECK(scrollDestinationY(s) == doctest::Approx(500.0f));

        animateScrollBy(s, 0.0f, 1e6f, web);
        CHECK(scrollDestinationY(s) == doctest::Approx(maxScrollY(s)));

        stopScrollMotion(s);
        CHECK(scrollDestinationY(s) == s->layout.scrollY);
    }

    TEST_CASE("scroll physics: the rubber band resists more the further out it goes and never passes half a viewport") {
        CHECK(rubberBand(50.0f, 30.0f, 100.0f, 100.0f, false) == doctest::Approx(80.0f));
        CHECK(rubberBand(90.0f, 30.0f, 100.0f, 100.0f, false) == doctest::Approx(100.0f));
        const float first = rubberBand(100.0f, 10.0f, 100.0f, 100.0f, true) - 100.0f;
        CHECK(first > 0.0f);
        CHECK(first < 10.0f);
        const float far = rubberBand(100.0f, 1000.0f, 100.0f, 100.0f, true);
        CHECK(far < 150.0f);
        CHECK(rubberBand(-20.0f, 30.0f, 100.0f, 100.0f, true) == doctest::Approx(10.0f));
    }

    TEST_CASE("scroll physics: a relayout keeps an elastic overshoot but clamps everything else") {
        LayoutTree t;
        PrimitiveNode *s = tallScroller(t);
        s->layout.scrollY = -30.0f;
        s->scroll.editMotion().elasticY = true;
        t.layout.markDirty();
        t.settle();
        CHECK(s->layout.scrollY == doctest::Approx(-30.0f));

        s->scroll.editMotion().elasticY = false;
        t.layout.markDirty();
        t.settle();
        CHECK(s->layout.scrollY == 0.0f);
    }
}
