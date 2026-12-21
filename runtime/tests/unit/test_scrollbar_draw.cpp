#include <doctest/doctest.h>

#include "scrollbar_fixture.h"

#include "layout/scrollbar.h"

#include <vector>

namespace creact::test {
    namespace {
        std::vector<BoxInstance> shownBars(const char *extra = nullptr) {
            ScrollbarFixture f(kOverflowingDown, extra);
            f.showBars();

            return f.draw();
        }
    }

    TEST_CASE("scrollbar fade: overlay bars show while scrolling, hold a second, then fade out") {
        ScrollbarFixture f;
        ScrollMotion &m = f.scroller->scroll.editMotion();
        m.overlayScrollbars = true;
        m.idleSeconds = 1.0e6f;
        CHECK_FALSE(tickScrollbar(f.scroller, 0.016f));
        CHECK(m.scrollbarAlpha == 0.0f);

        m.idleSeconds = 0.0f;
        CHECK(tickScrollbar(f.scroller, 0.04f));
        CHECK(m.scrollbarAlpha == doctest::Approx(0.5f));
        CHECK(tickScrollbar(f.scroller, 0.1f));
        CHECK(m.scrollbarAlpha == doctest::Approx(1.0f));

        m.idleSeconds = 0.5f;
        CHECK(tickScrollbar(f.scroller, 0.016f));
        CHECK(m.scrollbarAlpha == doctest::Approx(1.0f));

        m.idleSeconds = 1.2f;
        CHECK(tickScrollbar(f.scroller, 0.1f));
        CHECK(m.scrollbarAlpha == doctest::Approx(0.6f));
        for (int i = 0; i < 5; ++i) tickScrollbar(f.scroller, 0.1f);
        CHECK(m.scrollbarAlpha == 0.0f);
        CHECK_FALSE(tickScrollbar(f.scroller, 0.1f));
    }

    TEST_CASE("scrollbar fade: a hovered overlay bar fades back in and stays while idle") {
        ScrollbarFixture f;
        ScrollMotion &m = f.scroller->scroll.editMotion();
        m.overlayScrollbars = true;
        m.scrollbarAlpha = 0.0f;
        m.idleSeconds = 1.0e6f;
        m.scrollbarHover = ScrollbarAxis::Y;

        for (int i = 0; i < 5; ++i) tickScrollbar(f.scroller, 0.1f);

        CHECK(m.scrollbarAlpha == doctest::Approx(1.0f));
        CHECK_FALSE(tickScrollbar(f.scroller, 0.1f));
    }

    TEST_CASE("scrollbar fade: classic bars show at once and stay shown while idle") {
        ScrollbarFixture f;
        ScrollMotion &m = f.scroller->scroll.editMotion();
        m.overlayScrollbars = false;
        m.scrollbarAlpha = 0.0f;
        m.idleSeconds = 1.0e6f;

        CHECK(tickScrollbar(f.scroller, 0.016f));
        CHECK(m.scrollbarAlpha == 1.0f);
        CHECK_FALSE(tickScrollbar(f.scroller, 0.016f));
    }

    TEST_CASE("scrollbar fade: a container that does not overflow shows no bar") {
        ScrollbarFixture f(R"({"height":50,"flexShrink":0})");
        CHECK(scrollbarAxes(f.scroller) == ScrollbarAxis::None);
        tickScrollbar(f.scroller, 0.016f);
        CHECK(f.scroller->scroll.motion().scrollbarAlpha == 0.0f);
        f.showBars();
        CHECK(f.draw().empty());
    }

    TEST_CASE("scrollbar draw: a classic vertical bar is a track and a rounded thumb, not moved by the node's scroll") {
        ScrollbarFixture f;
        f.showBars();
        f.scroller->layout.scrollY = 300.0f;

        const std::vector<BoxInstance> boxes = f.draw();
        REQUIRE(boxes.size() == 2);
        CHECK(boxes[0].x == doctest::Approx(185.0f));
        CHECK(boxes[0].y == doctest::Approx(0.0f));
        CHECK(boxes[0].w == doctest::Approx(15.0f));
        CHECK(boxes[0].h == doctest::Approx(100.0f));
        CHECK(boxes[1].x == doctest::Approx(188.0f));
        CHECK(boxes[1].y + boxes[1].h == doctest::Approx(97.0f));
        CHECK(boxes[1].radius == doctest::Approx(4.5f));
        CHECK(boxes[1].fillR == 0.0f);
        CHECK(boxes[1].fillA > 0.2f);
    }

    TEST_CASE("scrollbar draw: two classic bars add the corner, overlay bars draw only the thumb until hovered") {
        ScrollbarFixture f(kOverflowingBothWays);
        f.showBars();
        CHECK(f.draw().size() == 5);

        f.showBars(true);
        CHECK(f.draw().size() == 2);
        f.scroller->scroll.editMotion().scrollbarHover = ScrollbarAxis::Y;
        CHECK(f.draw().size() == 3);

        f.scroller->scroll.editMotion().darkScheme = true;
        const std::vector<BoxInstance> boxes = f.draw();
        CHECK(boxes.back().fillR > 0.0f);

        f.scroller->scroll.editMotion().scrollbarAlpha = 0.0f;
        CHECK(f.draw().empty());
    }

    TEST_CASE("scrollbar draw: the bars follow the container's opacity") {
        const std::vector<BoxInstance> full = shownBars();
        const std::vector<BoxInstance> half = shownBars(R"({"opacity":0.5})");
        REQUIRE(half.size() == 2);
        REQUIRE(full.size() == 2);
        CHECK(half[1].fillA == doctest::Approx(full[1].fillA * 0.5f));
    }
}
