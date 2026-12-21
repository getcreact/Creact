#include <doctest/doctest.h>

#include "host_scroller_fixture.h"

#include "input/router/scroll.h"
#include "layout/scroll_extent.h"
#include "layout/scrollbar.h"

#include <cmath>
#include <cstdint>

namespace creact::test {
    TEST_CASE("host scroll clamp: on a settled tree an instant scroll to clamps right away and asks for a redraw, not a layout") {
        HostScroller h;
        REQUIRE(maxScrollY(h.node) == doctest::Approx(1900.0f));

        h.tree.scrollTo(h.handle, NAN, 5000.0f);
        CHECK(h.node->layout.scrollY == doctest::Approx(1900.0f));
        CHECK_FALSE(h.tree.layout().isDirty());
        CHECK(h.tree.takeRedrawRequest());
        CHECK_FALSE(h.tree.takeRedrawRequest());

        h.tree.scrollTo(h.handle, -50.0f, NAN);
        CHECK(h.node->layout.scrollX == doctest::Approx(0.0f));
        CHECK(h.node->layout.scrollY == doctest::Approx(1900.0f));
    }

    TEST_CASE("host scroll clamp: after a paint-only change an instant scroll to still clamps right away") {
        HostScroller h;
        h.setProps(R"({"backgroundColor":"#ff0000"})");
        REQUIRE(h.tree.layout().isDirty());

        h.tree.scrollTo(h.handle, NAN, 5000.0f);
        CHECK(h.node->layout.scrollY == doctest::Approx(1900.0f));
    }

    TEST_CASE("host scroll clamp: content appended in the same turn is reachable, clamping waits for the layout") {
        HostScroller h;
        h.appendBox(R"({"height":1000,"flexShrink":0})");

        h.tree.scrollTo(h.handle, NAN, 2500.0f);
        CHECK(h.node->layout.scrollY == doctest::Approx(2500.0f));
        CHECK(h.tree.layout().isDirty());

        h.settle();
        CHECK(h.node->layout.scrollY == doctest::Approx(2500.0f));
        CHECK(maxScrollY(h.node) == doctest::Approx(2900.0f));
    }

    TEST_CASE("host scroll clamp: boxes that do not scroll and unknown handles are left alone") {
        HostScroller h;
        const uint32_t box = h.appendBox(R"({"width":50,"height":50})");
        h.settle();
        constexpr uint32_t kUnknown = 0xFFFFu;

        for (const uint32_t handle: {box, kUnknown}) {
            h.tree.scrollTo(handle, 10.0f, 10.0f);
            h.tree.scrollBy(handle, 10.0f, 10.0f);
            h.tree.smoothScrollTo(handle, 10.0f, 10.0f);
        }

        const PrimitiveNode *b = h.tree.nodeForHandle(box);
        CHECK(b->layout.scrollX == 0.0f);
        CHECK(b->layout.scrollY == 0.0f);
        CHECK_FALSE(b->scroll.motion().animX.active);
        CHECK_FALSE(h.tree.takeRedrawRequest());
        CHECK(h.tree.getScrollX(kUnknown) == 0.0f);
        CHECK(h.tree.getScrollY(kUnknown) == 0.0f);
        CHECK(h.tree.getContentWidth(kUnknown) == 0.0f);
        CHECK(h.tree.getViewportHeight(kUnknown) == 0.0f);
    }

    TEST_CASE("host scroll clamp: an overflow hidden box scrolls from code, clamped to its content, without scrollbars") {
        HostScroller h(R"("overflow":"hidden")");
        CHECK(h.tree.getContentHeight(h.handle) == doctest::Approx(2000.0f));

        h.tree.scrollTo(h.handle, 120.0f, 5000.0f);
        CHECK(h.node->layout.scrollX == doctest::Approx(120.0f));
        CHECK(h.node->layout.scrollY == doctest::Approx(1900.0f));

        h.tree.smoothScrollTo(h.handle, NAN, 100.0f);
        h.tree.layout().tickScrollMomentum(1.0f);
        CHECK(h.node->layout.scrollY == doctest::Approx(100.0f));

        h.settle();
        CHECK(h.node->layout.scrollY == doctest::Approx(100.0f));
        CHECK(scrollbarAxes(h.node) == ScrollbarAxis::None);
        CHECK_FALSE(hasScrollableOverflow(h.node));
    }

    TEST_CASE("host scroll clamp: a hidden x axis beside a scrolling y axis moves only from code") {
        HostScroller h(R"("overflowX":"hidden","overflowY":"auto")");
        CHECK(maxScrollX(h.node) == 0.0f);
        CHECK(maxProgrammaticScrollX(h.node) == doctest::Approx(800.0f));
        CHECK(maxScrollY(h.node) == doctest::Approx(1900.0f));

        h.tree.scrollTo(h.handle, 300.0f, NAN);
        CHECK(h.node->layout.scrollX == doctest::Approx(300.0f));
        CHECK_FALSE(scrollsAlong(h.node, ScrollAxis::X));
        CHECK(scrollsAlong(h.node, ScrollAxis::Y));
    }
}
