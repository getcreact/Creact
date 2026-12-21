#include "layout_fixture.h"

#include <doctest/doctest.h>

namespace creact::test {
    TEST_CASE("layout classes: switching className drops the old class's props") {
        LayoutTree t;
        REQUIRE(t.loadStyles(R"({"wide":{"width":150,"opacity":0.5},"tall":{"height":80}})"));
        auto *box = t.add(t.root, R"({"className":"wide"})");
        t.settle();
        REQUIRE(box->layout.w == doctest::Approx(150.0f));
        REQUIRE(box->paint.opacity == doctest::Approx(0.5f));

        t.props(box, R"({"className":"tall"})");
        t.settle();

        CHECK(box->layout.h == doctest::Approx(80.0f));
        CHECK(box->paint.opacity == doctest::Approx(1.0f));
        CHECK(box->layout.w == doctest::Approx(400.0f));
    }

    TEST_CASE("layout classes: inline props keep beating classes when the class list changes") {
        LayoutTree t;
        REQUIRE(t.loadStyles(R"({"a":{"width":20},"b":{"width":30,"height":40}})"));
        auto *box = t.add(t.root, R"({"className":"a","width":10})");
        t.settle();
        REQUIRE(box->layout.w == doctest::Approx(10.0f));

        t.props(box, R"({"className":"b"})");
        t.settle();

        CHECK(box->layout.w == doctest::Approx(10.0f));
        CHECK(box->layout.h == doctest::Approx(40.0f));
    }

    TEST_CASE("layout classes: clearing an inline prop falls back to the class value") {
        LayoutTree t;
        REQUIRE(t.loadStyles(R"({"a":{"width":20}})"));
        auto *box = t.add(t.root, R"({"className":"a","width":10,"height":5})");
        t.settle();
        REQUIRE(box->layout.w == doctest::Approx(10.0f));

        t.props(box, R"({"width":null})");
        t.settle();

        CHECK(box->layout.w == doctest::Approx(20.0f));
    }
}
