#include "layout/paint/paint_text_values.h"

#include <doctest/doctest.h>

#include <optional>
#include <string>

namespace creact::test {
    TEST_CASE("paint text values: a length word keeps its number and unit") {
        const std::optional<TextLength> em = textLengthOfWord(" 1.5EM ");
        REQUIRE(em);
        CHECK(em->value == doctest::Approx(1.5f));
        CHECK(em->unit == TextLengthUnit::Em);

        CHECK(textLengthOfWord("40%")->unit == TextLengthUnit::Percent);
        CHECK(textLengthOfWord("3px")->unit == TextLengthUnit::Px);
        CHECK(textLengthOfWord("3")->unit == TextLengthUnit::None);
        CHECK_FALSE(textLengthOfWord("3vh"));
        CHECK_FALSE(textLengthOfWord("wide"));
    }

    TEST_CASE("paint text values: a number prop is a unitless length, other non-strings are not lengths") {
        const std::optional<TextLength> number = textLengthOf(PropValue{4.0});
        REQUIRE(number);
        CHECK(number->value == doctest::Approx(4.0f));
        CHECK(number->unit == TextLengthUnit::None);

        CHECK_FALSE(textLengthOf(PropValue{true}));
        CHECK_FALSE(textLengthOf(PropValue{}));
    }

    TEST_CASE("paint text values: a keyword matches a string holding that word, ignoring case and spaces") {
        CHECK(propIs(PropValue{std::string(" Normal")}, "normal"));
        CHECK_FALSE(propIs(PropValue{std::string("normally")}, "normal"));
        CHECK_FALSE(propIs(PropValue{1.0}, "normal"));
    }
}
