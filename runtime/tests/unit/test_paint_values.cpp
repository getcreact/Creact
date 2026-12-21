#include "layout/paint/paint_values.h"
#include "render/primitive_node.h"
#include "render/style/css_parts.h"
#include "render/style/paint_effects.h"

#include <doctest/doctest.h>

#include <optional>
#include <string>

namespace creact::test {
    TEST_CASE("paint values: isColorKey covers exactly the colour-valued paint keys") {
        for (const char *k:
             {"background", "backgroundColor", "backgroundImage", "borderBottomColor", "borderColor", "borderLeftColor",
              "borderRightColor", "borderTopColor", "color", "imageTint", "placeholderColor", "textColor"}) {
            CAPTURE(k);
            CHECK(isColorKey(k));
        }
        for (const char *k: {"width", "text", "fontFamily", "cursor", "transform"}) {
            CAPTURE(k);
            CHECK_FALSE(isColorKey(k));
        }
    }

    TEST_CASE("paint values: a keyword table lookup ignores case and surrounding space") {
        static constexpr CssKeyword<ObjectFit> kFits[] = {{"contain", ObjectFit::Contain}, {"cover", ObjectFit::Cover}};

        CHECK(cssKeyword<ObjectFit>("  COVER ", kFits) == ObjectFit::Cover);
        CHECK(cssKeyword<ObjectFit>("contain", kFits) == ObjectFit::Contain);
        CHECK_FALSE(cssKeyword<ObjectFit>("fill", kFits));
    }

    TEST_CASE("paint values: a prop value matches only when it is a known keyword string") {
        static constexpr CssKeyword<ObjectFit> kFits[] = {{"contain", ObjectFit::Contain}};

        CHECK(propKeyword<ObjectFit>(PropValue{std::string("contain")}, kFits) == ObjectFit::Contain);
        CHECK_FALSE(propKeyword<ObjectFit>(PropValue{std::string("cover")}, kFits));
        CHECK_FALSE(propKeyword<ObjectFit>(PropValue{1.0}, kFits));
        CHECK_FALSE(propKeyword<ObjectFit>(PropValue{}, kFits));
    }

    TEST_CASE("paint values: line height keeps its unit, normal and garbage are told apart") {
        const std::optional<LineHeightValue> percent = parseLineHeight("150%");
        REQUIRE(percent);
        CHECK(percent->unit == LineHeightUnit::Multiplier);
        CHECK(percent->value == doctest::Approx(1.5f));

        const std::optional<LineHeightValue> px = parseLineHeight("24px");
        REQUIRE(px);
        CHECK(px->unit == LineHeightUnit::Px);
        CHECK(px->value == doctest::Approx(24.0f));

        const std::optional<LineHeightValue> normal = parseLineHeight("normal");
        REQUIRE(normal);
        CHECK(normal->unit == creact::LineHeightUnit::Normal);
        CHECK_FALSE(parseLineHeight("tall"));
    }

    TEST_CASE("paint values: font weights come from numbers, keywords and numeric strings") {
        CHECK(parseFontWeight(PropValue{1200.0}) == 1000);
        CHECK(parseFontWeight(PropValue{std::string("bold")}) == 700);
        CHECK(parseFontWeight(PropValue{std::string("350")}) == 350);
        CHECK_FALSE(parseFontWeight(PropValue{std::string("heavy")}));
    }

    TEST_CASE("paint values: a colour comes from a CSS colour string only") {
        const std::optional<Color> red = colorOf(PropValue{std::string("#ff0000")});
        REQUIRE(red);
        CHECK(red->r == doctest::Approx(1.0f));
        CHECK_FALSE(colorOf(PropValue{std::string("not-a-color")}));
    }

    TEST_CASE("paint values: angle units convert to degrees and a bare number must be zero") {
        CHECK(cssAngle("0.5turn").value_or(-1.0f) == doctest::Approx(180.0f));
        CHECK(cssAngle(" 100grad ").value_or(-1.0f) == doctest::Approx(90.0f));
        CHECK(cssAngle("0").value_or(-1.0f) == doctest::Approx(0.0f));
        CHECK_FALSE(cssAngle("45"));
        CHECK_FALSE(cssAngle("45px"));
    }
}
