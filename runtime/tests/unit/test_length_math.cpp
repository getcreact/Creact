#include "layout/yoga/length_math.h"
#include "layout/yoga/length_units.h"

#include <doctest/doctest.h>

#include <optional>

namespace creact::test {
    TEST_CASE("length math: unit names match case-insensitively and scale into one term") {
        const CssLengthUnit *rem = findLengthUnit("REM");
        REQUIRE(rem);
        CHECK(rem->field == &LengthTerms::px);
        CHECK(rem->factor == doctest::Approx(16));

        const CssLengthUnit *dvh = findLengthUnit("dvh");
        REQUIRE(dvh);
        CHECK(dvh->field == &LengthTerms::vh);

        CHECK(findLengthUnit("") == nullptr);
        CHECK(findLengthUnit("pxx") == nullptr);
    }

    TEST_CASE("length math: numbers and lengths combine only where CSS allows it") {
        const CssLengthUnit &px = *findLengthUnit("px");

        const std::optional<CalcValue> product = multiplyValues(numberValue(3), dimensionValue(2, px));
        REQUIRE(product);
        CHECK_FALSE(product->isNumber);
        CHECK(product->expr.linear.px == doctest::Approx(6));

        CHECK_FALSE(multiplyValues(dimensionValue(2, px), dimensionValue(3, px)));
        CHECK_FALSE(divideValues(dimensionValue(2, px), numberValue(0)));
        CHECK_FALSE(divideValues(numberValue(2), dimensionValue(2, px)));
        CHECK_FALSE(addValues(numberValue(1), dimensionValue(2, px), 1.0f));

        const std::optional<CalcValue> zeroPlusLength = addValues(numberValue(0), dimensionValue(2, px), -1.0f);
        REQUIRE(zeroPlusLength);
        CHECK(zeroPlusLength->expr.linear.px == doctest::Approx(-2));

        CHECK(asLength(numberValue(0)).has_value());
        CHECK_FALSE(asLength(numberValue(1)).has_value());
    }
}
