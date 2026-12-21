#include <doctest/doctest.h>

#include "scrollbar_fixture.h"

#include "layout/scroll_extent.h"
#include "layout/scrollbar.h"

namespace creact::test {
    namespace {
        constexpr float kTrackLength = 94.0f;
    }

    TEST_CASE("scrollbar geometry: the classic vertical thumb is sized by viewport over content and follows the offset") {
        ScrollbarFixture f;
        REQUIRE(maxScrollY(f.scroller) == doctest::Approx(300.0f));
        CHECK(scrollbarAxes(f.scroller) == ScrollbarAxis::Y);

        ScrollbarGeometry g = scrollbarGeometry(f.scroller, ScrollbarAxis::Y);
        REQUIRE(g.visible);
        CHECK(g.track.x == doctest::Approx(185.0f));
        CHECK(g.track.y == doctest::Approx(0.0f));
        CHECK(g.track.w == doctest::Approx(15.0f));
        CHECK(g.track.h == doctest::Approx(100.0f));
        const float thumb = kTrackLength * 100.0f / 400.0f;
        CHECK(g.thumb.h == doctest::Approx(thumb));
        CHECK(g.thumb.y == doctest::Approx(3.0f));
        CHECK(g.thumb.x == doctest::Approx(188.0f));
        CHECK(g.thumb.w == doctest::Approx(9.0f));

        f.scroller->layout.scrollY = 150.0f;
        g = scrollbarGeometry(f.scroller, ScrollbarAxis::Y);
        CHECK(g.thumb.y == doctest::Approx(3.0f + (kTrackLength - thumb) * 0.5f));

        f.scroller->layout.scrollY = 300.0f;
        g = scrollbarGeometry(f.scroller, ScrollbarAxis::Y);
        CHECK(g.thumb.y + g.thumb.h == doctest::Approx(97.0f));
        CHECK_FALSE(scrollbarGeometry(f.scroller, ScrollbarAxis::X).visible);
    }

    TEST_CASE("scrollbar geometry: a long content keeps the minimum thumb, and overscroll shrinks it against the edge") {
        ScrollbarFixture f(R"({"height":4000,"flexShrink":0})");
        ScrollbarGeometry g = scrollbarGeometry(f.scroller, ScrollbarAxis::Y);
        REQUIRE(g.visible);
        CHECK(g.thumb.h == doctest::Approx(20.0f));

        f.scroller->layout.scrollY = -5.0f;
        g = scrollbarGeometry(f.scroller, ScrollbarAxis::Y);
        CHECK(g.thumb.h == doctest::Approx(15.0f));
        CHECK(g.thumb.y == doctest::Approx(3.0f));
    }

    TEST_CASE("scrollbar geometry: with both bars the corner belongs to neither") {
        ScrollbarFixture f(kOverflowingBothWays);
        REQUIRE(scrollbarAxes(f.scroller) == (ScrollbarAxis::Y | ScrollbarAxis::X));

        const ScrollbarGeometry y = scrollbarGeometry(f.scroller, ScrollbarAxis::Y);
        const ScrollbarGeometry x = scrollbarGeometry(f.scroller, ScrollbarAxis::X);
        CHECK(y.track.h == doctest::Approx(85.0f));
        CHECK(x.track.x == doctest::Approx(0.0f));
        CHECK(x.track.y == doctest::Approx(85.0f));
        CHECK(x.track.w == doctest::Approx(185.0f));
        CHECK(x.track.h == doctest::Approx(15.0f));

        CHECK(hitScrollbar(f.scroller, 190.0f, 10.0f).axis == ScrollbarAxis::Y);
        CHECK(hitScrollbar(f.scroller, 190.0f, 10.0f).part == ScrollbarPart::Thumb);
        CHECK(hitScrollbar(f.scroller, 190.0f, 70.0f).part == ScrollbarPart::Track);
        CHECK(hitScrollbar(f.scroller, 100.0f, 90.0f).axis == ScrollbarAxis::X);
        CHECK(hitScrollbar(f.scroller, 190.0f, 90.0f).part == ScrollbarPart::None);
        CHECK(hitScrollbar(f.scroller, 100.0f, 50.0f).part == ScrollbarPart::None);
    }

    TEST_CASE("scrollbar geometry: borders inset the bars into the padding box") {
        ScrollbarFixture f(kOverflowingDown, R"({"borderWidth":4})");
        const ScrollbarGeometry g = scrollbarGeometry(f.scroller, ScrollbarAxis::Y);
        CHECK(g.track.x == doctest::Approx(f.scroller->layout.w - 4.0f - 15.0f));
        CHECK(g.track.y == doctest::Approx(4.0f));
        CHECK(g.track.h == doctest::Approx(f.scroller->layout.h - 8.0f));
    }

    TEST_CASE("scrollbar geometry: a thumb position maps back to a scroll offset, clamped to the range") {
        ScrollbarFixture f;
        const ScrollbarGeometry g = scrollbarGeometry(f.scroller, ScrollbarAxis::Y);
        CHECK(scrollOffsetForThumb(g, g.travelStart) == doctest::Approx(0.0f));
        CHECK(scrollOffsetForThumb(g, g.travelStart + g.travel * 0.5f) == doctest::Approx(150.0f));
        CHECK(scrollOffsetForThumb(g, g.travelStart + g.travel + 50.0f) == doctest::Approx(300.0f));
        CHECK(scrollOffsetForThumb(g, -50.0f) == doctest::Approx(0.0f));
    }

    TEST_CASE("scrollbar geometry: a horizontal-only scroller lays its thumb along x and maps it back to the x offset") {
        ScrollbarFixture f(kOverflowingBothWays, R"({"overflowX":"scroll","overflowY":"hidden"})");
        REQUIRE(scrollbarAxes(f.scroller) == ScrollbarAxis::X);

        ScrollbarGeometry g = scrollbarGeometry(f.scroller, ScrollbarAxis::X);
        REQUIRE(g.visible);
        const float thumb = 194.0f * 200.0f / 450.0f;
        CHECK(g.thumb.x == doctest::Approx(3.0f));
        CHECK(g.thumb.y == doctest::Approx(88.0f));
        CHECK(g.thumb.w == doctest::Approx(thumb));
        CHECK(g.thumb.h == doctest::Approx(9.0f));
        CHECK(scrollOffsetForThumb(g, g.travelStart + g.travel * 0.5f) == doctest::Approx(125.0f));

        f.scroller->layout.scrollX = 250.0f;
        g = scrollbarGeometry(f.scroller, ScrollbarAxis::X);
        CHECK(g.thumb.x + g.thumb.w == doctest::Approx(197.0f));
    }

    TEST_CASE("scrollbar geometry: an explicit offset places the thumb without moving the scroller") {
        ScrollbarFixture f;
        const ScrollbarGeometry atOffset = scrollbarGeometryAt(f.scroller, ScrollbarAxis::Y, 150.0f);
        CHECK(f.scroller->layout.scrollY == 0.0f);

        f.scroller->layout.scrollY = 150.0f;
        const ScrollbarGeometry scrolled = scrollbarGeometry(f.scroller, ScrollbarAxis::Y);
        CHECK(atOffset.thumb.y == doctest::Approx(scrolled.thumb.y));
        CHECK(atOffset.thumb.h == doctest::Approx(scrolled.thumb.h));
    }

    TEST_CASE("scrollbar geometry: a box too small for the insets shows no bar") {
        ScrollbarFixture f(kOverflowingDown, R"({"height":6})");
        REQUIRE(includes(scrollbarAxes(f.scroller), ScrollbarAxis::Y));

        CHECK_FALSE(scrollbarGeometry(f.scroller, ScrollbarAxis::Y).visible);
    }
}
