#include <doctest/doctest.h>

#include "fixed_draw_fixture.h"
#include "layout_fixture.h"

#include "input/hit_test.h"
#include "input/node_coordinates.h"
#include "layout/fixed_position.h"
#include "layout/scroll_extent.h"
#include "layout/sticky.h"
#include "render/backend/draw/draw_list.h"

#include <yoga/Yoga.h>

#include <cstddef>
#include <optional>

namespace creact::test {
    TEST_CASE("fixed: a fixed child of a scrolled container stays put and is not clipped by it") {
        LayoutTree f;
        auto *scroller = f.add(f.root,
                               R"({"marginTop":40,"marginLeft":30,"width":200,"height":100,"overflowY":"auto"})");
        auto *content = f.add(scroller, R"({"height":500})");
        auto *fixed = f.add(scroller, R"({"position":"fixed","top":10,"left":20,"width":50,"height":30})");
        fill(content, 0.0f, 1.0f, 0.0f);
        fill(fixed, 1.0f, 0.0f, 0.0f);
        f.settle();
        REQUIRE(isFixedPosition(fixed));
        CHECK(fixedContainingBlock(fixed) == f.root);

        scroller->layout.scrollY = 60.0f;
        const DrawList list = drawnFrame(f.root);

        const std::optional<size_t> box = boxIndex(list, 1.0f, 0.0f, 0.0f);
        const AffineBounds b = boundsOf(list, box);
        CHECK(b.x0 == doctest::Approx(20));
        CHECK(b.y0 == doctest::Approx(10));
        CHECK(b.x1 == doctest::Approx(70));
        CHECK(b.y1 == doctest::Approx(40));
        CHECK(clipDepthAt(list, box) == 0);
        CHECK(clipDepthAt(list, boxIndex(list, 0.0f, 1.0f, 0.0f)) == 1);

        CHECK(hitTest(f.root, 25.0f, 15.0f) == fixed);
        const HitResult hit = hitTestWithLocalPoint(f.root, 25.0f, 15.0f);
        CHECK(hit.localX == doctest::Approx(5));
        CHECK(hit.localY == doctest::Approx(5));
        CHECK(hitTest(f.root, 100.0f, 80.0f) == content);
        CHECK(screenBounds(fixed).y == doctest::Approx(10));

        SUBCASE("a scroller scrolled out of view still lets its fixed child paint and be hit") {
            f.props(scroller, R"({"marginTop":1000})");
            f.settle();
            const DrawList far = drawnFrame(f.root);
            const AffineBounds fb = boundsOf(far, boxIndex(far, 1.0f, 0.0f, 0.0f));
            CHECK(fb.y0 == doctest::Approx(10));
            CHECK_FALSE(boxIndex(far, 0.0f, 1.0f, 0.0f));
            CHECK(hitTest(f.root, 25.0f, 15.0f) == fixed);
        }
    }

    TEST_CASE("fixed: a transformed ancestor is the containing block") {
        LayoutTree f;
        auto *scroller = f.add(f.root, R"({"height":300,"overflowY":"auto"})");
        auto *wrapper = f.add(scroller, R"({"marginTop":50,"marginLeft":50,"width":200,"height":200,)"
                                        R"J("transform":"translateX(10px)"})J");
        auto *fixed = f.add(wrapper, R"({"position":"fixed","top":5,"left":5,"width":20,"height":20})");
        f.add(scroller, R"({"height":1000})");
        fill(fixed, 1.0f, 0.0f, 0.0f);
        f.settle();
        REQUIRE_FALSE(wrapper->paint.transform.isIdentity());
        CHECK(fixedContainingBlock(fixed) == wrapper);
        CHECK(YGNodeGetParent(fixed->yoga) == wrapper->yoga);
        CHECK(fixed->layout.x == doctest::Approx(55));
        CHECK(fixed->layout.y == doctest::Approx(55));

        scroller->layout.scrollY = 20.0f;
        const DrawList list = drawnFrame(f.root);
        const std::optional<size_t> box = boxIndex(list, 1.0f, 0.0f, 0.0f);
        const AffineBounds b = boundsOf(list, box);
        CHECK(b.x0 == doctest::Approx(65));
        CHECK(b.y0 == doctest::Approx(35));
        CHECK(clipDepthAt(list, box) == 1);

        CHECK(hitTest(f.root, 70.0f, 40.0f) == fixed);
        CHECK(hitTest(f.root, 62.0f, 40.0f) == wrapper);
        CHECK(screenBounds(fixed).x == doctest::Approx(65));
        CHECK(screenBounds(fixed).y == doctest::Approx(35));
    }

    TEST_CASE("fixed: scroll extent ignores fixed children") {
        LayoutTree f;
        auto *scroller = f.add(f.root, R"({"width":200,"height":100,"overflowY":"auto","overflowX":"auto"})");
        f.add(scroller, R"({"height":50})");
        auto *fixed = f.add(scroller, R"({"position":"fixed","top":250,"left":350,"width":40,"height":40})");
        f.settle();

        CHECK(scroller->layout.contentH == doctest::Approx(50));
        CHECK(scroller->layout.contentW == doctest::Approx(200));
        CHECK(maxScrollY(scroller) == doctest::Approx(0));
        CHECK(maxScrollX(scroller) == doctest::Approx(0));

        SUBCASE("unless the scroller is its containing block, like an absolute box") {
            f.props(scroller, R"({"contain":"layout"})");
            f.props(fixed, R"({"top":150,"left":10})");
            f.settle();
            CHECK(fixedContainingBlock(fixed) == scroller);
            CHECK(scroller->layout.contentH == doctest::Approx(190));
            CHECK(maxScrollY(scroller) == doctest::Approx(90));
        }
    }

    TEST_CASE("sticky: a header sticks to the top of its scrollport, then scrolls away with its section") {
        LayoutTree f;
        auto *scroller = f.add(f.root, R"({"height":100,"width":100,"overflowY":"auto"})");
        auto *section = f.add(scroller, R"({"height":150})");
        auto *header = f.add(section, R"({"position":"sticky","top":0,"height":20})");
        f.add(section, R"({"height":130})");
        auto *after = f.add(scroller, R"({"height":300})");
        fill(header, 1.0f, 0.0f, 0.0f);
        f.settle();

        const auto headerY = [&]() {
            const DrawList list = drawnFrame(f.root);

            return boundsOf(list, boxIndex(list, 1.0f, 0.0f, 0.0f)).y0;
        };

        CHECK(headerY() == doctest::Approx(0));

        scroller->layout.scrollY = 60.0f;
        CHECK(headerY() == doctest::Approx(0));
        CHECK(hitTest(f.root, 50.0f, 10.0f) == header);
        CHECK(screenBounds(header).y == doctest::Approx(0));

        scroller->layout.scrollY = 140.0f;
        CHECK(headerY() == doctest::Approx(-10));
        CHECK(hitTest(f.root, 50.0f, 5.0f) == header);
        CHECK(hitTest(f.root, 50.0f, 15.0f) == after);
        const HitResult hit = hitTestWithLocalPoint(f.root, 50.0f, 5.0f);
        CHECK(hit.localY == doctest::Approx(15));
    }

    TEST_CASE("sticky: a viewport-relative inset uses its own tree's viewport while another tree lays out") {
        LayoutTree mine;
        auto *scroller = mine.add(mine.root, R"({"height":100,"width":100,"overflowY":"auto"})");
        auto *section = mine.add(scroller, R"({"height":300})");
        auto *header = mine.add(section, R"({"position":"sticky","top":"10vh","height":20})");
        mine.add(section, R"({"height":280})");
        mine.settle(400.0f, 300.0f);

        LayoutTree other;
        other.settle(1000.0f, 1000.0f);

        scroller->layout.scrollY = 100.0f;
        CHECK(stickyOffsetOf(header).dy == doctest::Approx(130.0f));
    }
}
