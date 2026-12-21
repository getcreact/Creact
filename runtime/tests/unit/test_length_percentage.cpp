#include "render/style/length_percentage.h"

#include <doctest/doctest.h>

#include <optional>

namespace creact::test {
    TEST_CASE("length percentage: a plain pixel or unitless length has no percentage") {
        const std::optional<LengthPercentage> pixels = parseLengthPercentage("12px");
        REQUIRE(pixels);
        CHECK(pixels->px == doctest::Approx(12.0f));
        CHECK(pixels->percent == doctest::Approx(0.0f));

        const std::optional<LengthPercentage> unitless = parseLengthPercentage(" -4.5 ");
        REQUIRE(unitless);
        CHECK(unitless->px == doctest::Approx(-4.5f));
        CHECK(unitless->percent == doctest::Approx(0.0f));
    }

    TEST_CASE("length percentage: a plain percentage has no pixel part") {
        const std::optional<LengthPercentage> v = parseLengthPercentage("150%");
        REQUIRE(v);
        CHECK(v->percent == doctest::Approx(150.0f));
        CHECK(v->px == doctest::Approx(0.0f));
    }

    TEST_CASE("length percentage: calc sums percentages and pixels in any order") {
        const std::optional<LengthPercentage> sum = parseLengthPercentage("calc(50% + 10px)");
        REQUIRE(sum);
        CHECK(sum->percent == doctest::Approx(50.0f));
        CHECK(sum->px == doctest::Approx(10.0f));

        const std::optional<LengthPercentage> difference = parseLengthPercentage("calc(100% - 20px)");
        REQUIRE(difference);
        CHECK(difference->percent == doctest::Approx(100.0f));
        CHECK(difference->px == doctest::Approx(-20.0f));

        const std::optional<LengthPercentage> mixedOrder = parseLengthPercentage("CALC( 4px - 25% + 1px )");
        REQUIRE(mixedOrder);
        CHECK(mixedOrder->percent == doctest::Approx(-25.0f));
        CHECK(mixedOrder->px == doctest::Approx(5.0f));
    }

    TEST_CASE("length percentage: resolve scales the percentage by the base") {
        const LengthPercentage v{50.0f, 10.0f};
        CHECK(v.resolve(200.0f) == doctest::Approx(110.0f));
        CHECK(v.resolve(0.0f) == doctest::Approx(10.0f));
    }

    TEST_CASE("length percentage: other units and malformed calc are rejected") {
        CHECK_FALSE(parseLengthPercentage("2em"));
        CHECK_FALSE(parseLengthPercentage("calc(50% + 1rem)"));
        CHECK_FALSE(parseLengthPercentage("calc(50% +10px)"));
        CHECK_FALSE(parseLengthPercentage("calc(50% + 10px"));
        CHECK_FALSE(parseLengthPercentage("calc(50% * 2)"));
        CHECK_FALSE(parseLengthPercentage("auto"));
        CHECK_FALSE(parseLengthPercentage(""));
    }
}
