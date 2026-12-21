#include <doctest/doctest.h>

#include "render/style/paint_effects.h"

#include <optional>
#include <string_view>

namespace creact::test {
    namespace {
        struct Position {
            LengthPercentage x;
            LengthPercentage y;
        };

        std::optional<Position> positionOf(std::string_view text) {
            Position p;
            if (!parseObjectPosition(text, &p.x, &p.y)) return std::nullopt;

            return p;
        }

        void checkAxis(const LengthPercentage &actual, float percent, float px) {
            CHECK(actual.percent == doctest::Approx(percent));
            CHECK(actual.px == doctest::Approx(px));
        }
    }

    TEST_CASE("css position: one keyword or length centres the other axis") {
        const std::optional<Position> bottom = positionOf("bottom");
        REQUIRE(bottom);
        checkAxis(bottom->x, 50.0f, 0.0f);
        checkAxis(bottom->y, 100.0f, 0.0f);

        const std::optional<Position> length = positionOf("10px");
        REQUIRE(length);
        checkAxis(length->x, 0.0f, 10.0f);
        checkAxis(length->y, 50.0f, 0.0f);
    }

    TEST_CASE("css position: two keywords may come in either order") {
        const std::optional<Position> topLeft = positionOf("top left");
        REQUIRE(topLeft);
        checkAxis(topLeft->x, 0.0f, 0.0f);
        checkAxis(topLeft->y, 0.0f, 0.0f);

        const std::optional<Position> topCenter = positionOf("top center");
        REQUIRE(topCenter);
        checkAxis(topCenter->x, 50.0f, 0.0f);
        checkAxis(topCenter->y, 0.0f, 0.0f);
    }

    TEST_CASE("css position: with a length the first value is horizontal and the second vertical") {
        const std::optional<Position> p = positionOf("left 20%");
        REQUIRE(p);
        checkAxis(p->x, 0.0f, 0.0f);
        checkAxis(p->y, 20.0f, 0.0f);

        CHECK_FALSE(positionOf("10px left"));
        CHECK_FALSE(positionOf("top 10px"));
        CHECK_FALSE(positionOf("left right"));
    }

    TEST_CASE("css position: four values offset each axis from the named edge") {
        const std::optional<Position> p = positionOf("right 10px bottom 20%");
        REQUIRE(p);
        checkAxis(p->x, 100.0f, -10.0f);
        checkAxis(p->y, 80.0f, 0.0f);

        const std::optional<Position> swapped = positionOf("top 5px left 15px");
        REQUIRE(swapped);
        checkAxis(swapped->x, 0.0f, 15.0f);
        checkAxis(swapped->y, 0.0f, 5.0f);
    }

    TEST_CASE("css position: four values need two edges of different axes, never center") {
        CHECK_FALSE(positionOf("left 10px right 20px"));
        CHECK_FALSE(positionOf("center 10px top 20px"));
        CHECK_FALSE(positionOf("left top 10px 20px"));
        CHECK_FALSE(positionOf("left 10px top"));
    }
}
