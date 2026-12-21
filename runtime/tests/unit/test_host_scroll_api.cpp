#include <doctest/doctest.h>

#include "host_scroller_fixture.h"

#include "layout/scroll_physics.h"

#include <cmath>

namespace creact::test {
    TEST_CASE("host scroll api: scroll to and scroll by jump, smooth scroll to always eases") {
        HostScroller h;
        h.tree.scrollTo(h.handle, NAN, 300.0f);
        CHECK(h.node->layout.scrollY == doctest::Approx(300.0f));
        h.tree.scrollBy(h.handle, NAN, 50.0f);
        CHECK(h.node->layout.scrollY == doctest::Approx(350.0f));

        h.tree.smoothScrollTo(h.handle, NAN, 0.0f);
        CHECK(h.node->layout.scrollY == doctest::Approx(350.0f));
        CHECK(scrollDestinationY(h.node) == doctest::Approx(0.0f));

        h.tree.layout().tickScrollMomentum(1.0f);
        CHECK(h.node->layout.scrollY == doctest::Approx(0.0f));
    }

    TEST_CASE("host scroll api: smooth scroll behavior makes scroll to and scroll by animate") {
        HostScroller h;
        h.setProps(R"({"scrollBehavior":"smooth"})");

        h.tree.scrollTo(h.handle, NAN, 400.0f);
        CHECK(h.node->layout.scrollY == doctest::Approx(0.0f));
        CHECK(scrollDestinationY(h.node) == doctest::Approx(400.0f));

        h.tree.scrollBy(h.handle, NAN, 100.0f);
        CHECK(scrollDestinationY(h.node) == doctest::Approx(500.0f));

        h.tree.layout().tickScrollMomentum(1.0f);
        CHECK(h.node->layout.scrollY == doctest::Approx(500.0f));
    }

    TEST_CASE("host scroll api: x and y move on their own, a NaN or infinite coordinate keeps that axis") {
        HostScroller h;
        h.tree.scrollTo(h.handle, 120.0f, NAN);
        CHECK(h.node->layout.scrollX == doctest::Approx(120.0f));
        CHECK(h.node->layout.scrollY == doctest::Approx(0.0f));

        h.tree.scrollBy(h.handle, 30.0f, NAN);
        CHECK(h.node->layout.scrollX == doctest::Approx(150.0f));

        h.tree.scrollTo(h.handle, 10.0f, 20.0f);
        CHECK(h.node->layout.scrollX == doctest::Approx(10.0f));
        CHECK(h.node->layout.scrollY == doctest::Approx(20.0f));

        h.tree.scrollTo(h.handle, INFINITY, 40.0f);
        h.tree.scrollBy(h.handle, -INFINITY, 5.0f);
        CHECK(h.node->layout.scrollX == doctest::Approx(10.0f));
        CHECK(h.node->layout.scrollY == doctest::Approx(45.0f));

        CHECK(h.tree.getScrollX(h.handle) == doctest::Approx(10.0f));
        CHECK(h.tree.getContentWidth(h.handle) == doctest::Approx(1000.0f));
        CHECK(h.tree.getViewportWidth(h.handle) == doctest::Approx(200.0f));
    }

    TEST_CASE("host scroll api: scroll by during a smooth scroll is relative to its destination") {
        HostScroller h;
        h.tree.smoothScrollTo(h.handle, 400.0f, NAN);
        REQUIRE(h.node->scroll.motion().animX.active);

        h.tree.scrollBy(h.handle, 100.0f, NAN);

        CHECK(h.node->layout.scrollX == doctest::Approx(500.0f));
        CHECK_FALSE(h.node->scroll.motion().animX.active);
    }

    TEST_CASE("host scroll api: a jump on y keeps a smooth scroll on x animating") {
        HostScroller h;
        h.tree.smoothScrollTo(h.handle, 100.0f, NAN);
        REQUIRE(h.node->scroll.motion().animX.active);

        h.tree.scrollTo(h.handle, NAN, 200.0f);

        CHECK(h.node->layout.scrollY == doctest::Approx(200.0f));
        CHECK(h.node->scroll.motion().animX.active);
        CHECK(scrollDestinationX(h.node) == doctest::Approx(100.0f));
    }
}
