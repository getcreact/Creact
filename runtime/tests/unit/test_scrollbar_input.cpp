#include <doctest/doctest.h>

#include "scrollbar_fixture.h"

#include "input/router/context.h"
#include "input/router/scrollbar_input.h"
#include "layout/scroll_physics.h"
#include "layout/scrollbar.h"

namespace creact::test {
    namespace {
        struct InputFixture : ScrollbarFixture {
            RouterContext ctx{nullptr};
            ScrollbarInput input{ctx};

            InputFixture() {
                ctx.root = tree.root;
                showBars();
            }

            float thumbGrabY() const { return scrollbarGeometry(scroller, ScrollbarAxis::Y).thumb.y + 5.0f; }
        };
    }

    TEST_CASE("scrollbar input: dragging the thumb moves the offset with the pointer and holds the scroller") {
        InputFixture f;
        const ScrollbarGeometry g = scrollbarGeometry(f.scroller, ScrollbarAxis::Y);
        const float grabY = f.thumbGrabY();

        REQUIRE(f.input.onDown(192.0f, grabY, 0, 1000.0));
        CHECK(f.input.dragging());
        CHECK(f.scroller->scroll.motion().held);
        CHECK(f.scroller->scroll.motion().scrollbarDrag == ScrollbarAxis::Y);

        f.ctx.visualDirty = false;
        CHECK(f.input.onMove(20.0f, grabY + g.travel * 0.5f));
        CHECK(f.scroller->layout.scrollY == doctest::Approx(150.0f));
        CHECK(f.ctx.visualDirty);

        CHECK(f.input.onMove(20.0f, grabY + 500.0f));
        CHECK(f.scroller->layout.scrollY == doctest::Approx(300.0f));

        CHECK(f.input.onUp(20.0f, grabY + 500.0f, 0));
        CHECK_FALSE(f.input.dragging());
        CHECK_FALSE(f.scroller->scroll.motion().held);
        CHECK(f.scroller->scroll.motion().scrollbarDrag == ScrollbarAxis::None);
        CHECK(f.scroller->scroll.motion().scrollbarHover == ScrollbarAxis::None);
    }

    TEST_CASE("scrollbar input: a secondary release mid-drag goes to the content and keeps the drag") {
        InputFixture f;
        const float grabY = f.thumbGrabY();
        REQUIRE(f.input.onDown(192.0f, grabY, 0, 1000.0));

        CHECK_FALSE(f.input.onUp(192.0f, grabY, 2));
        CHECK(f.input.dragging());
        CHECK(f.scroller->scroll.motion().held);

        CHECK(f.input.onUp(192.0f, grabY, 0));
        CHECK_FALSE(f.input.dragging());
    }

    TEST_CASE("scrollbar input: pressing the track pages toward the press and repeats while held") {
        InputFixture f;
        REQUIRE(f.input.onDown(192.0f, 90.0f, 0, 1000.0));
        CHECK_FALSE(f.input.dragging());
        CHECK(scrollDestinationY(f.scroller) == doctest::Approx(87.5f));

        f.input.tick(1100.0);
        CHECK(scrollDestinationY(f.scroller) == doctest::Approx(87.5f));
        f.input.tick(1300.0);
        CHECK(scrollDestinationY(f.scroller) == doctest::Approx(175.0f));
        CHECK(f.input.onUp(192.0f, 90.0f, 0));
        f.input.tick(2000.0);
        CHECK(scrollDestinationY(f.scroller) == doctest::Approx(175.0f));

        stopScrollMotion(f.scroller);
        f.scroller->layout.scrollY = 300.0f;
        REQUIRE(f.input.onDown(192.0f, 10.0f, 0, 3000.0));
        CHECK(scrollDestinationY(f.scroller) == doctest::Approx(212.5f));
        f.input.onUp(192.0f, 10.0f, 0);
    }

    TEST_CASE("scrollbar input: presses off the bars, and secondary buttons, go to the content") {
        InputFixture f;
        CHECK_FALSE(f.input.onDown(100.0f, 50.0f, 0, 1000.0));
        CHECK_FALSE(f.input.onDown(192.0f, 10.0f, 2, 1000.0));
        CHECK_FALSE(f.input.onUp(100.0f, 50.0f, 0));
    }

    TEST_CASE("scrollbar input: hovering an overlay bar widens it, and a faded overlay bar is not grabbed until hovered") {
        InputFixture f;
        f.scroller->scroll.editMotion().overlayScrollbars = true;
        f.scroller->scroll.editMotion().scrollbarAlpha = 0.0f;
        CHECK(scrollbarThickness(f.scroller, ScrollbarAxis::Y) == doctest::Approx(8.0f));
        CHECK_FALSE(f.input.onDown(196.0f, 10.0f, 0, 1000.0));

        CHECK_FALSE(f.input.onMove(196.0f, 50.0f));
        CHECK(f.scroller->scroll.motion().scrollbarHover == ScrollbarAxis::Y);
        CHECK(scrollbarThickness(f.scroller, ScrollbarAxis::Y) == doctest::Approx(11.0f));
        CHECK(f.ctx.visualDirty);

        f.input.onMove(190.0f, 50.0f);
        CHECK(f.scroller->scroll.motion().scrollbarHover == ScrollbarAxis::Y);

        f.input.onMove(100.0f, 50.0f);
        CHECK(f.scroller->scroll.motion().scrollbarHover == ScrollbarAxis::None);
        CHECK(scrollbarThickness(f.scroller, ScrollbarAxis::Y) == doctest::Approx(8.0f));

        f.input.onMove(196.0f, 50.0f);
        f.input.onLeave();
        CHECK(f.scroller->scroll.motion().scrollbarHover == ScrollbarAxis::None);
    }

    TEST_CASE("scrollbar input: forget drops a destroyed scroller mid-drag") {
        InputFixture f;
        REQUIRE(f.input.onDown(192.0f, f.thumbGrabY(), 0, 1000.0));

        f.input.forget(f.scroller);

        CHECK_FALSE(f.input.dragging());
        CHECK_FALSE(f.input.onUp(0.0f, 0.0f, 0));
    }
}
