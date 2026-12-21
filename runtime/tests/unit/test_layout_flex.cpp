#include "layout_fixture.h"

#include <doctest/doctest.h>

namespace creact::test {
    TEST_CASE("layout flex: an item does not shrink below its content width") {
        LayoutTree f;
        auto *row = f.add(f.root, R"({"display":"flex","width":200,"height":40})");
        auto *item = f.add(row);
        f.add(item, R"({"width":300,"height":10})");
        auto *other = f.add(row, R"({"width":100})");
        f.settle();

        CHECK(item->layout.w == doctest::Approx(300));
        CHECK(other->layout.w == doctest::Approx(0));

        SUBCASE("min-width:0 lets it shrink") {
            f.props(item, R"({"minWidth":0})");
            f.settle();
            CHECK(item->layout.w == doctest::Approx(150));
            CHECK(other->layout.w == doctest::Approx(50));
        }

        SUBCASE("a definite width caps the content minimum") {
            f.props(item, R"({"width":150})");
            f.settle();
            CHECK(item->layout.w == doctest::Approx(150));
            CHECK(other->layout.w == doctest::Approx(50));
        }
    }

    TEST_CASE("layout flex: a scroll container's flex base size is its max-content size, not the container's") {
        LayoutTree f;
        auto *row = f.add(f.root, R"({"display":"flex","width":200,"height":40})");
        auto *scroller = f.add(row, R"({"overflow":"auto"})");
        f.add(scroller, R"({"width":300,"height":10})");
        auto *other = f.add(row, R"({"width":100})");
        f.settle();

        CHECK(scroller->layout.w == doctest::Approx(150));
        CHECK(other->layout.w == doctest::Approx(50));

        f.props(scroller, R"({"flexBasis":50})");
        f.settle();
        CHECK(scroller->layout.w == doctest::Approx(50));
        CHECK(other->layout.w == doctest::Approx(100));
    }

    TEST_CASE("layout flex: a column of fixed-height rows overflows unless the growing list scrolls") {
        LayoutTree f;
        auto *page = f.add(f.root, R"({"display":"flex","flexDirection":"column","height":300,"width":100})");
        auto *header = f.add(page, R"({"height":50,"flexShrink":0})");
        auto *list = f.add(page, R"({"flex":1})");
        for (int i = 0; i < 10; ++i) f.add(list, R"({"height":40})");
        f.settle();

        CHECK(header->layout.h == doctest::Approx(50));
        CHECK(list->layout.y == doctest::Approx(50));
        CHECK(list->layout.h == doctest::Approx(400));
        CHECK(page->layout.h == doctest::Approx(300));

        f.props(list, R"({"overflowY":"auto"})");
        f.settle();

        CHECK(list->layout.y == doctest::Approx(50));
        CHECK(list->layout.h == doctest::Approx(250));
        CHECK(list->layout.contentH == doctest::Approx(400));
        CHECK(page->layout.h == doctest::Approx(300));
    }

    TEST_CASE("layout flex: rowGap and columnGap space a wrapping row, gap sets both") {
        LayoutTree f;
        auto *row = f.add(f.root, R"({"display":"flex","flexWrap":"wrap","width":100,"rowGap":10,"columnGap":20})");
        auto *a = f.add(row, R"({"width":40,"height":10})");
        auto *b = f.add(row, R"({"width":40,"height":10})");
        auto *c = f.add(row, R"({"width":40,"height":10})");
        f.settle();

        CHECK(a->layout.x == doctest::Approx(0));
        CHECK(b->layout.x == doctest::Approx(60));
        CHECK(b->layout.y == doctest::Approx(0));
        CHECK(c->layout.x == doctest::Approx(0));
        CHECK(c->layout.y == doctest::Approx(20));

        f.props(row, R"({"rowGap":null,"columnGap":null,"gap":5})");
        f.settle();

        CHECK(b->layout.x == doctest::Approx(45));
        CHECK(c->layout.y == doctest::Approx(15));
    }

    TEST_CASE("layout flex: flexFlow column wrap wraps into columns and safe center centres each item") {
        LayoutTree f;
        auto *box = f.add(f.root, R"({"display":"flex","flexFlow":"column wrap","height":20,"width":200,)"
                                  R"("alignItems":"safe center","justifyContent":"normal"})");
        auto *a = f.add(box, R"({"width":20,"height":15})");
        auto *b = f.add(box, R"({"width":20,"height":15})");
        f.settle();

        CHECK(a->layout.y == doctest::Approx(0));
        CHECK(b->layout.y == doctest::Approx(0));
        CHECK(a->layout.x == doctest::Approx(40));
        CHECK(b->layout.x == doctest::Approx(140));
    }

    TEST_CASE("layout flex: an auto left margin pushes an item to the end of the row") {
        LayoutTree f;
        auto *row = f.add(f.root, R"({"display":"flex","width":300})");
        auto *first = f.add(row, R"({"width":50,"height":10})");
        auto *last = f.add(row, R"({"width":50,"height":10,"marginLeft":"auto"})");
        f.settle();

        CHECK(first->layout.x == doctest::Approx(0));
        CHECK(last->layout.x == doctest::Approx(250));
    }

    TEST_CASE("layout flex: a percentage gap resolves against the container") {
        LayoutTree f;
        auto *row = f.add(f.root, R"({"display":"flex","width":200,"columnGap":"10%"})");
        f.add(row, R"({"width":10,"height":10})");
        auto *second = f.add(row, R"({"width":10,"height":10})");
        f.settle();

        CHECK(second->layout.x == doctest::Approx(30));
    }
}
