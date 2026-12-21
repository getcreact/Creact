#include <doctest/doctest.h>

#include "scrollbar_fixture.h"

#include "diagnostics/log.h"
#include "layout/scroll_extent.h"
#include "layout/scrollbar.h"

#include <vector>

namespace creact::test {
    TEST_CASE("scrollbar style: a thin width narrows the bar, none hides it while the container still scrolls") {
        ScrollbarFixture f(kOverflowingDown, R"({"scrollbarWidth":"thin"})");
        CHECK(f.scroller->scroll.style.scrollbarWidth == ScrollbarWidth::Thin);
        CHECK(scrollbarThickness(f.scroller, ScrollbarAxis::Y) == doctest::Approx(11.0f));

        f.tree.props(f.scroller, R"({"scrollbarWidth":"none"})");
        CHECK(f.scroller->scroll.style.scrollbarWidth == ScrollbarWidth::None);
        f.showBars();
        CHECK(scrollbarAxes(f.scroller) == ScrollbarAxis::None);
        CHECK(f.draw().empty());
        CHECK(maxScrollY(f.scroller) == doctest::Approx(300.0f));

        f.tree.props(f.scroller, R"({"scrollbarWidth":null})");
        CHECK(f.scroller->scroll.style.scrollbarWidth == ScrollbarWidth::Auto);
    }

    TEST_CASE("scrollbar style: two colours paint the thumb and track, auto, null or a single colour restore the platform colours") {
        ScrollbarFixture f(kOverflowingDown, R"J({"scrollbarColor":"#ff0000 rgb(0, 0, 255)"})J");
        const ScrollStyle &s = f.scroller->scroll.style;
        REQUIRE(s.scrollbarColorSet);
        CHECK(s.scrollbarThumb.r == doctest::Approx(1.0f));
        CHECK(s.scrollbarTrack.b == doctest::Approx(1.0f));

        f.showBars();
        const std::vector<BoxInstance> boxes = f.draw();
        REQUIRE(boxes.size() == 2);
        CHECK(boxes[0].fillB == doctest::Approx(1.0f));
        CHECK(boxes[1].fillR == doctest::Approx(1.0f));
        CHECK(boxes[1].fillA == doctest::Approx(1.0f));

        f.tree.props(f.scroller, R"({"scrollbarColor":"auto"})");
        CHECK_FALSE(s.scrollbarColorSet);
        f.tree.props(f.scroller, R"({"scrollbarColor":"#ff0000 #00ff00"})");
        CHECK(s.scrollbarColorSet);
        f.tree.props(f.scroller, R"({"scrollbarColor":null})");
        CHECK_FALSE(s.scrollbarColorSet);
        f.tree.props(f.scroller, R"({"scrollbarColor":"#ff0000"})");
        CHECK_FALSE(s.scrollbarColorSet);
    }

    TEST_CASE("scrollbar style: a stable gutter warns once that no space is reserved, an unknown value warns on its own") {
        diag::resetWarnOnce("scrollbarGutter");
        ScrollbarFixture f(kOverflowingDown, R"({"scrollbarGutter":"stable both-edges"})");
        CHECK(diag::warnOnceCount("scrollbarGutter-stable") == 1);

        f.tree.props(f.scroller, R"({"scrollbarGutter":"stable"})");
        f.tree.props(f.scroller, R"({"scrollbarGutter":null})");
        f.tree.props(f.scroller, R"({"scrollbarGutter":"auto"})");
        CHECK(diag::warnOnceCount("scrollbarGutter") == 1);

        f.tree.props(f.scroller, R"({"scrollbarGutter":"wide"})");
        CHECK(diag::warnOnceCount("scrollbarGutter:wide") == 1);
    }
}
