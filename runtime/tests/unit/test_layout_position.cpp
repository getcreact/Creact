#include "layout/fixed_position.h"
#include "layout/sticky.h"
#include "layout_fixture.h"

#include <doctest/doctest.h>
#include <yoga/Yoga.h>

namespace creact::test {
    TEST_CASE("layout position: static by default, so absolute anchors to the nearest positioned ancestor") {
        LayoutTree f;
        auto *outer = f.add(f.root, R"({"position":"relative","width":300,"height":300,"marginLeft":10})");
        auto *inner = f.add(outer, R"({"width":100,"height":100,"marginTop":50})");
        auto *abs = f.add(inner, R"({"position":"absolute","top":0,"right":0,"width":"50%","height":10})");
        f.settle();

        CHECK(abs->layout.y == doctest::Approx(0));
        CHECK(abs->layout.w == doctest::Approx(150));
        CHECK(abs->layout.x == doctest::Approx(10 + 300 - 150));

        f.props(inner, R"({"position":"relative"})");
        f.settle();
        CHECK(abs->layout.y == doctest::Approx(50));
        CHECK(abs->layout.w == doctest::Approx(50));
    }

    TEST_CASE("layout position: absolute without block insets sits at its static position below the boxes before it") {
        LayoutTree f;
        auto *box = f.add(f.root, R"({"position":"relative","width":200,"paddingTop":4})");
        auto *first = f.add(box, R"({"height":30,"marginBottom":5})");
        auto *abs = f.add(box, R"({"position":"absolute","width":50,"height":10,"marginTop":2})");
        auto *after = f.add(box, R"({"height":20})");
        f.settle();

        CHECK(abs->layout.x == doctest::Approx(0));
        CHECK(abs->layout.y == doctest::Approx(4 + 30 + 5 + 2));
        CHECK(after->layout.y == doctest::Approx(4 + 35));

        SUBCASE("a top inset places it against the containing block instead") {
            f.props(abs, R"({"top":0})");
            f.settle();
            CHECK(abs->layout.y == doctest::Approx(2));
        }

        SUBCASE("first in its parent it keeps the content-box start") {
            f.layout.removeChild(box, first);
            f.settle();
            CHECK(abs->layout.y == doctest::Approx(4 + 2));
        }
    }

    TEST_CASE("layout position: relative moves the box by its insets and leaves its sibling alone") {
        LayoutTree f;
        auto *box = f.add(f.root, R"({"width":200})");
        auto *moved = f.add(box, R"({"position":"relative","top":5,"left":7,"height":20})");
        auto *sibling = f.add(box, R"({"height":20})");
        f.settle();

        CHECK(moved->layout.x == doctest::Approx(7));
        CHECK(moved->layout.y == doctest::Approx(5));
        CHECK(moved->layout.w == doctest::Approx(200));
        CHECK(sibling->layout.x == doctest::Approx(0));
        CHECK(sibling->layout.y == doctest::Approx(20));
    }

    TEST_CASE("layout position: fixed is laid out against the viewport, not its ancestors") {
        LayoutTree f;
        auto *scroller = f.add(f.root, R"({"position":"relative","marginTop":40,"marginLeft":30,"width":200,)"
                                       R"("height":100,"overflow":"auto"})");
        auto *fixed = f.add(scroller, R"({"position":"fixed","top":10,"left":20,"width":"50%","height":"10vh"})");
        f.settle(400, 300);

        CHECK(fixed->layout.x == doctest::Approx(20));
        CHECK(fixed->layout.y == doctest::Approx(10));
        CHECK(fixed->layout.w == doctest::Approx(200));
        CHECK(fixed->layout.h == doctest::Approx(30));
        CHECK(isFixedPosition(fixed));

        SUBCASE("contain: layout makes a containing block") {
            f.props(scroller, R"({"contain":"layout"})");
            f.settle(400, 300);
            CHECK(fixed->layout.x == doctest::Approx(50));
            CHECK(fixed->layout.y == doctest::Approx(50));
            CHECK(fixed->layout.w == doctest::Approx(100));
        }

        SUBCASE("back to static it rejoins its parent") {
            f.props(fixed, R"({"position":null})");
            f.settle(400, 300);
            CHECK(fixed->layout.x == doctest::Approx(30));
            CHECK(fixed->layout.y == doctest::Approx(40));
            CHECK(YGNodeGetParent(fixed->yoga) == scroller->yoga);
        }

        SUBCASE("moving the subtree keeps the Yoga tree consistent") {
            auto *other = f.add(f.root, R"({"height":10})");
            f.layout.removeChild(scroller, fixed);
            f.layout.appendChild(other, fixed);
            f.settle(400, 300);
            CHECK(fixed->layout.x == doctest::Approx(20));
            CHECK(YGNodeGetParent(fixed->yoga) == f.root->yoga);
        }
    }

    TEST_CASE("layout position: sticky stays in flow and sticks inside its scrollport while scrolling") {
        LayoutTree f;
        auto *scroller = f.add(f.root, R"({"height":100,"width":100,"overflowY":"auto"})");
        auto *section = f.add(scroller, R"({"height":150})");
        auto *header = f.add(section, R"({"position":"sticky","top":0,"height":20})");
        auto *body = f.add(section, R"({"height":130})");
        f.add(scroller, R"({"height":300})");
        f.settle();

        CHECK(header->layout.y == doctest::Approx(0));
        CHECK(body->layout.y == doctest::Approx(20));
        CHECK(stickyOffsetOf(header).dy == doctest::Approx(0));

        scroller->layout.scrollY = 60;
        CHECK(stickyOffsetOf(header).dy == doctest::Approx(60));
        scroller->layout.scrollY = 200;
        CHECK(stickyOffsetOf(header).dy == doctest::Approx(130));
        CHECK(accumulatedStickyOffset(body).dy == doctest::Approx(0));
        CHECK(stickyOffsetOf(body).dy == doctest::Approx(0));
    }

    TEST_CASE("layout position: sticky keeps its top inset from the scrollport of a scroller further up") {
        LayoutTree f;
        auto *scroller = f.add(f.root, R"({"height":100,"width":100,"overflowY":"auto"})");
        auto *page = f.add(scroller);
        auto *section = f.add(page, R"({"height":460})");
        f.add(section, R"({"height":40})");
        auto *header = f.add(section, R"({"position":"sticky","top":10,"height":20})");
        f.add(section, R"({"height":400})");
        f.add(page, R"({"height":300})");
        f.settle();

        CHECK(header->layout.y == doctest::Approx(40));
        CHECK(stickyOffsetOf(header).dy == doctest::Approx(0));

        scroller->layout.scrollY = 30;
        CHECK(stickyOffsetOf(header).dy == doctest::Approx(0));
        scroller->layout.scrollY = 50;
        CHECK(stickyOffsetOf(header).dy == doctest::Approx(20));
        scroller->layout.scrollY = 600;
        CHECK(stickyOffsetOf(header).dy == doctest::Approx(400));
    }
}
