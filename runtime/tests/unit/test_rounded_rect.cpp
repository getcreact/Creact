#include "render/node_transform.h"

#include <doctest/doctest.h>

namespace creact::test {
    namespace {
        RoundedRect roundedSquare(float radius) {
            return RoundedRect{0.0f, 0.0f, 100.0f, 100.0f, {radius, radius, radius, radius}};
        }
    }

    TEST_CASE("rounded rect: edges are inclusive at the start and exclusive at the end") {
        const RoundedRect r = roundedSquare(0.0f);
        CHECK(roundedRectContains(r, 0.0f, 0.0f));
        CHECK(roundedRectContains(r, 50.0f, 50.0f));
        CHECK(roundedRectContains(r, 99.9f, 99.9f));
        CHECK_FALSE(roundedRectContains(r, 100.0f, 50.0f));
        CHECK_FALSE(roundedRectContains(r, 50.0f, 100.0f));
        CHECK_FALSE(roundedRectContains(r, -0.1f, 50.0f));
        CHECK_FALSE(roundedRectContains(r, 50.0f, -0.1f));
    }

    TEST_CASE("rounded rect: each corner follows its arc") {
        const RoundedRect r = roundedSquare(20.0f);
        CHECK_FALSE(roundedRectContains(r, 2.0f, 2.0f));
        CHECK(roundedRectContains(r, 7.0f, 7.0f));
        CHECK_FALSE(roundedRectContains(r, 98.0f, 2.0f));
        CHECK(roundedRectContains(r, 93.0f, 7.0f));
        CHECK_FALSE(roundedRectContains(r, 98.0f, 98.0f));
        CHECK(roundedRectContains(r, 93.0f, 93.0f));
        CHECK_FALSE(roundedRectContains(r, 2.0f, 98.0f));
        CHECK(roundedRectContains(r, 7.0f, 93.0f));
    }

    TEST_CASE("rounded rect: the middle of each edge is inside") {
        const RoundedRect r = roundedSquare(20.0f);
        CHECK(roundedRectContains(r, 50.0f, 0.0f));
        CHECK(roundedRectContains(r, 99.5f, 50.0f));
        CHECK(roundedRectContains(r, 50.0f, 99.5f));
        CHECK(roundedRectContains(r, 0.0f, 50.0f));
    }

    TEST_CASE("rounded rect: a square corner next to a rounded one stays square") {
        const RoundedRect r{0.0f, 0.0f, 100.0f, 100.0f, {20.0f, 0.0f, 0.0f, 0.0f}};
        CHECK_FALSE(roundedRectContains(r, 2.0f, 2.0f));
        CHECK(roundedRectContains(r, 99.0f, 1.0f));
        CHECK(roundedRectContains(r, 1.0f, 99.0f));
    }

    TEST_CASE("rounded rect: a radius past half the shorter side keeps its arc beyond the middle") {
        const RoundedRect r{0.0f, 0.0f, 300.0f, 50.0f, {40.0f, 40.0f, 0.0f, 0.0f}};
        CHECK_FALSE(roundedRectContains(r, 1.0f, 20.0f));
        CHECK(roundedRectContains(r, 5.0f, 30.0f));
        CHECK(roundedRectContains(r, 1.0f, 49.0f));
        CHECK_FALSE(roundedRectContains(r, 299.0f, 20.0f));
    }
}
