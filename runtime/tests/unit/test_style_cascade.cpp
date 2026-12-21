#include <doctest/doctest.h>

#include "layout_fixture.h"

namespace creact::test {
    TEST_CASE("class cascade: the higher rank wins over className order") {
        LayoutTree t;
        REQUIRE(t.loadStyles(R"({"early":{"width":20,"_rank":2},"late":{"width":30,"_rank":1}})"));
        auto *box = t.add(t.root, R"({"className":["early","late"]})");
        t.settle();

        CHECK(box->layout.w == doctest::Approx(20.0f));
    }

    TEST_CASE("class cascade: unranked classes keep className order") {
        LayoutTree t;
        REQUIRE(t.loadStyles(R"({"a":{"width":20},"b":{"width":30}})"));
        auto *box = t.add(t.root, R"({"className":["a","b"]})");
        t.settle();

        CHECK(box->layout.w == doctest::Approx(30.0f));
    }

    TEST_CASE("class cascade: a per-prop rank map ranks each prop on its own") {
        LayoutTree t;
        REQUIRE(t.loadStyles(R"({
        "a":{"width":20,"height":5,"_rank":{"width":3}},
        "b":{"width":30,"height":9,"_rank":{"width":2,"height":1}}
    })"));
        auto *box = t.add(t.root, R"({"className":["a","b"]})");
        t.settle();

        CHECK(box->layout.w == doctest::Approx(20.0f));
        CHECK(box->layout.h == doctest::Approx(9.0f));
    }

    TEST_CASE("class cascade: a null class value clears a lower-ranked one") {
        LayoutTree t;
        REQUIRE(t.loadStyles(R"({"a":{"opacity":0.5,"_rank":1},"b":{"opacity":null,"_rank":2}})"));
        auto *box = t.add(t.root, R"({"className":["b","a"]})");
        t.settle();

        CHECK(box->paint.opacity == doctest::Approx(1.0f));
    }

    TEST_CASE("class cascade: an important class prop beats the inline prop") {
        LayoutTree t;
        REQUIRE(t.loadStyles(R"({"a":{"width":20,"height":20,"_important":["width"]}})"));
        auto *box = t.add(t.root, R"({"className":"a","width":10,"height":10})");
        t.settle();

        CHECK(box->layout.w == doctest::Approx(20.0f));
        CHECK(box->layout.h == doctest::Approx(10.0f));
    }

    TEST_CASE("class cascade: a rank past the int range still outranks a small one") {
        LayoutTree t;
        REQUIRE(t.loadStyles(R"({"early":{"width":20,"_rank":1e12},"late":{"width":30,"_rank":1}})"));
        auto *box = t.add(t.root, R"({"className":["early","late"]})");
        t.settle();

        CHECK(box->layout.w == doctest::Approx(20.0f));
    }
}
