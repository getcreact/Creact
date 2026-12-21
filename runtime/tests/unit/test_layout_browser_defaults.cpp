#include "layout_fixture.h"

#include <doctest/doctest.h>

namespace creact::test {
    TEST_CASE("browser defaults: an element without display is a block that stacks and stretches its children") {
        LayoutTree f;
        auto *box = f.add(f.root, R"({"width":200,"height":100})");
        auto *a = f.add(box, R"({"height":30})");
        auto *b = f.add(box, R"({"height":90})");
        f.settle();

        CHECK(a->layout.w == doctest::Approx(200));
        CHECK(b->layout.y == doctest::Approx(30));
        CHECK(b->layout.h == doctest::Approx(90));
    }

    TEST_CASE("browser defaults: flexDirection without display flex does nothing") {
        LayoutTree f;
        auto *box = f.add(f.root, R"({"width":200,"flexDirection":"row"})");
        auto *a = f.add(box, R"({"height":10})");
        auto *b = f.add(box, R"({"height":10})");
        f.settle();

        CHECK(b->layout.y == doctest::Approx(10));
        CHECK(a->layout.w == doctest::Approx(200));
    }

    TEST_CASE("browser defaults: display flex is a row whose items shrink") {
        LayoutTree f;
        auto *row = f.add(f.root, R"({"display":"flex","width":400,"height":50})");
        auto *a = f.add(row, R"({"width":300})");
        auto *b = f.add(row, R"({"width":300})");
        f.settle();

        CHECK(a->layout.x == doctest::Approx(0));
        CHECK(b->layout.y == doctest::Approx(0));
        CHECK(a->layout.w == doctest::Approx(200));
        CHECK(b->layout.x == doctest::Approx(200));
        CHECK(a->layout.h == doctest::Approx(50));

        f.props(a, R"({"flexShrink":0})");
        f.settle();
        CHECK(a->layout.w == doctest::Approx(300));
        CHECK(b->layout.w == doctest::Approx(100));
    }

    TEST_CASE("browser defaults: a single flex number gives equal shares whatever the content") {
        LayoutTree f;
        auto *row = f.add(f.root, R"({"display":"flex","width":300})");
        auto *a = f.add(row, R"({"flex":1,"paddingLeft":0})");
        auto *b = f.add(row, R"({"flex":1})");
        f.add(a, R"({"width":40,"height":10})");
        f.add(b, R"({"width":100,"height":10})");
        f.settle();

        CHECK(a->layout.w == doctest::Approx(150));
        CHECK(b->layout.w == doctest::Approx(150));
    }

    TEST_CASE("browser defaults: content-box by default, border-box on request") {
        LayoutTree f;
        auto *box = f.add(f.root, R"({"width":100,"height":50,"padding":10,"borderWidth":2})");
        f.settle();
        CHECK(box->layout.w == doctest::Approx(124));
        CHECK(box->layout.h == doctest::Approx(74));

        f.props(box, R"({"boxSizing":"border-box"})");
        f.settle();
        CHECK(box->layout.w == doctest::Approx(100));
        CHECK(box->layout.h == doctest::Approx(50));

        f.props(box, R"({"boxSizing":null})");
        f.settle();
        CHECK(box->layout.w == doctest::Approx(124));
    }
}
