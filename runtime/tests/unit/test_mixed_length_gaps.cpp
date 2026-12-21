#include "layout_fixture.h"

#include <doctest/doctest.h>

namespace creact::test {
    namespace {
        float secondChildOffset(LayoutTree &t, PrimitiveNode *column) {
            t.add(column, R"({"width":10,"height":10})");
            auto *below = t.add(column, R"({"width":10,"height":10})");
            t.settle(400.0f, 300.0f);

            return below->layout.y - column->layout.y;
        }
    }

    TEST_CASE("mixed length gaps: a calc gap resolves each axis against the container's own content box") {
        LayoutTree t;
        auto *row = t.add(
            t.root, R"J({"display":"flex","flexDirection":"row","width":200,"height":100,"gap":"calc(10% + 2px)"})J");
        t.add(row, R"({"width":10,"height":10})");
        auto *second = t.add(row, R"({"width":10,"height":10})");
        auto *column = t.add(t.root, R"J({"width":200,"height":100,"rowGap":"calc(10% + 2px)"})J");
        t.add(column, R"({"width":10,"height":10})");
        auto *below = t.add(column, R"({"width":10,"height":10})");
        t.settle(400.0f, 300.0f);

        CHECK(second->layout.x - row->layout.x == doctest::Approx(32.0f));
        CHECK(below->layout.y - column->layout.y == doctest::Approx(22.0f));
    }

    TEST_CASE("mixed length gaps: a plain gap replaces an earlier calc gap") {
        LayoutTree t;
        auto *row = t.add(
            t.root, R"J({"display":"flex","flexDirection":"row","width":200,"height":100,"gap":"calc(10% + 2px)"})J");
        t.add(row, R"({"width":10,"height":10})");
        auto *second = t.add(row, R"({"width":10,"height":10})");
        t.settle(400.0f, 300.0f);

        t.props(row, R"({"gap":4})");
        t.settle(400.0f, 300.0f);

        CHECK(second->layout.x - row->layout.x == doctest::Approx(14.0f));
    }

    TEST_CASE("mixed length gaps: an explicit rowGap wins over a calc gap") {
        LayoutTree t;
        auto *column = t.add(t.root, R"J({"width":200,"height":100,"gap":"calc(10% + 2px)","rowGap":3})J");

        CHECK(secondChildOffset(t, column) == doctest::Approx(13.0f));
    }

    TEST_CASE("mixed length gaps: an explicit rowGap set before a calc gap still wins") {
        LayoutTree t;
        auto *column = t.add(t.root, R"J({"width":200,"height":100,"rowGap":3,"gap":"calc(10% + 2px)"})J");

        CHECK(secondChildOffset(t, column) == doctest::Approx(13.0f));
    }

    TEST_CASE("mixed length gaps: clearing a calc gap keeps an explicit rowGap") {
        LayoutTree t;
        auto *column = t.add(t.root, R"J({"width":200,"height":100,"gap":"calc(10% + 2px)","rowGap":3})J");
        const float before = secondChildOffset(t, column);
        REQUIRE(before == doctest::Approx(13.0f));

        t.props(column, R"({"gap":null})");
        t.settle(400.0f, 300.0f);

        CHECK(column->children[1]->layout.y - column->layout.y == doctest::Approx(13.0f));
    }

    TEST_CASE("mixed length gaps: clearing an explicit rowGap falls back to the calc gap") {
        LayoutTree t;
        auto *column = t.add(t.root, R"J({"width":200,"height":100,"gap":"calc(10% + 2px)","rowGap":3})J");
        REQUIRE(secondChildOffset(t, column) == doctest::Approx(13.0f));

        t.props(column, R"({"rowGap":null})");
        t.settle(400.0f, 300.0f);

        CHECK(column->children[1]->layout.y - column->layout.y == doctest::Approx(22.0f));
    }
}
