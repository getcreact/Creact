#include <doctest/doctest.h>

#include "layout/yoga/layout_warn.h"
#include "layout/yoga/length_expr.h"
#include "layout/yoga/yoga_keywords.h"
#include "layout/yoga/yoga_lengths.h"

#include <string>

namespace creact::test {
    namespace {
        Length decodeText(const char *css) {
            return decodeLength(PropValue{std::string(css)});
        }

        void checkPoint(const char *css, float px) {
            const Length l = decodeText(css);
            CHECK_MESSAGE(l.unit == LengthUnit::Point, css);
            CHECK_MESSAGE(l.value == doctest::Approx(px), css);
        }

        float evalExpr(const Length &l, float base, float vw, float vh) {
            REQUIRE(l.expr.get() != nullptr);

            return l.expr->eval(LengthContext{base, vw, vh});
        }
    }

    TEST_CASE("decodeLength: null resets, a number is points, a bool is invalid") {
        CHECK(decodeLength(PropValue{}).unit == LengthUnit::Reset);
        CHECK(decodeLength(PropValue{12.5}).unit == LengthUnit::Point);
        CHECK(decodeLength(PropValue{12.5}).value == doctest::Approx(12.5f));
        CHECK(decodeLength(PropValue{true}).unit == LengthUnit::Invalid);
    }

    TEST_CASE("decodeLength: auto, pixels, units and plain calc become exact points") {
        CHECK(decodeText("auto").unit == LengthUnit::Auto);
        checkPoint("12px", 12);
        checkPoint("2rem", 32);
        checkPoint("1in", 96);
        checkPoint("calc(1px + 2px)", 3);
    }

    TEST_CASE("decodeLength: percentages stay percent, px plus percent sums become mixed") {
        const Length percent = decodeText("50%");
        CHECK(percent.unit == LengthUnit::Percent);
        CHECK(percent.value == doctest::Approx(50));

        CHECK(decodeText("calc(0px + 50%)").unit == LengthUnit::Percent);

        const Length mixed = decodeText("calc(50% - 10px)");
        REQUIRE(mixed.unit == LengthUnit::Mixed);
        CHECK(mixed.mixed.percent == doctest::Approx(50));
        CHECK(mixed.mixed.px == doctest::Approx(-10));
        CHECK(mixed.expr.get() == nullptr);
    }

    TEST_CASE("decodeLength: viewport units and min/max/clamp keep the expression") {
        const Length vw = decodeText("50vw");
        REQUIRE(vw.unit == LengthUnit::Expr);
        CHECK(evalExpr(vw, 0, 800, 600) == doctest::Approx(400));

        const Length min = decodeText("min(10px, 5%)");
        REQUIRE(min.unit == LengthUnit::Expr);
        CHECK(evalExpr(min, 100, 0, 0) == doctest::Approx(5));
        CHECK(evalExpr(min, 1000, 0, 0) == doctest::Approx(10));

        const Length clamp = decodeText("clamp(12px, 2vw, 24px)");
        REQUIRE(clamp.unit == LengthUnit::Expr);
        CHECK(evalExpr(clamp, 0, 300, 0) == doctest::Approx(12));
        CHECK(evalExpr(clamp, 0, 800, 0) == doctest::Approx(16));
        CHECK(evalExpr(clamp, 0, 3000, 0) == doctest::Approx(24));

        const Length max = decodeText("max(2vh, 8px)");
        REQUIRE(max.unit == LengthUnit::Expr);
        CHECK(evalExpr(max, 0, 0, 1000) == doctest::Approx(20));
        CHECK(evalExpr(max, 0, 0, 100) == doctest::Approx(8));
    }

    TEST_CASE("decodeLength: an unreadable length warns once and is read as far as it parses") {
        resetLayoutWarnings();
        checkPoint("12 apples", 12);
        CHECK(layoutWarningCount() == 1);

        checkPoint("12 apples", 12);
        CHECK(layoutWarningCount() == 1);

        CHECK(decodeText("apples").unit == LengthUnit::Invalid);
        CHECK(layoutWarningCount() == 2);
        resetLayoutWarnings();
    }

    TEST_CASE("alignKeyword: safety prefixes, baselines and self positions map to the plain mode") {
        CHECK(alignKeyword("center") == AlignMode::Center);
        CHECK(alignKeyword("safe center") == AlignMode::Center);
        CHECK(alignKeyword("unsafe end") == AlignMode::End);
        CHECK(alignKeyword("first baseline") == AlignMode::Baseline);
        CHECK(alignKeyword("last baseline") == AlignMode::Baseline);
        CHECK(alignKeyword("self-start") == AlignMode::Start);
        CHECK(alignKeyword("self-end") == AlignMode::End);
        CHECK(alignKeyword("stretch") == AlignMode::Stretch);
        CHECK(alignKeyword("space-between") == AlignMode::SpaceBetween);
    }

    TEST_CASE("alignKeyword: normal, auto, left/right and unknown words are unset") {
        for (const char *s: {"normal", "legacy", "auto", "left", "right", "sideways", ""}) {
            CHECK_MESSAGE(alignKeyword(s) == AlignMode::Unset, s);
        }
    }

    TEST_CASE("justifyKeyword: left and right are start and end, normal and stretch are unset") {
        CHECK(justifyKeyword("left") == JustifyMode::Start);
        CHECK(justifyKeyword("right") == JustifyMode::End);
        CHECK(justifyKeyword("safe center") == JustifyMode::Center);
        CHECK(justifyKeyword("space-evenly") == JustifyMode::SpaceEvenly);
        CHECK(justifyKeyword("normal") == JustifyMode::Unset);
        CHECK(justifyKeyword("stretch") == JustifyMode::Unset);
        CHECK(justifyKeyword("sideways") == JustifyMode::Unset);
    }

    TEST_CASE("justifySelfKeyword: takes align values and maps left and right to start and end") {
        CHECK(justifySelfKeyword("left") == AlignMode::Start);
        CHECK(justifySelfKeyword("right") == AlignMode::End);
        CHECK(justifySelfKeyword("center") == AlignMode::Center);
        CHECK(justifySelfKeyword("stretch") == AlignMode::Stretch);
        CHECK(justifySelfKeyword("auto") == AlignMode::Unset);
        CHECK(justifySelfKeyword("sideways") == AlignMode::Unset);
    }

    TEST_CASE("flexDirectionKeyword and flexWrapKeyword: direction and wrap keywords map their values and leave the other property's words unset") {
        CHECK(flexDirectionKeyword("row") == FlexDirectionMode::Row);
        CHECK(flexDirectionKeyword("row-reverse") == FlexDirectionMode::RowReverse);
        CHECK(flexDirectionKeyword("column") == FlexDirectionMode::Column);
        CHECK(flexDirectionKeyword("column-reverse") == FlexDirectionMode::ColumnReverse);
        CHECK(flexDirectionKeyword("wrap") == FlexDirectionMode::Unset);

        CHECK(flexWrapKeyword("nowrap") == FlexWrapMode::NoWrap);
        CHECK(flexWrapKeyword("wrap") == FlexWrapMode::Wrap);
        CHECK(flexWrapKeyword("wrap-reverse") == FlexWrapMode::WrapReverse);
        CHECK(flexWrapKeyword("row") == FlexWrapMode::Unset);
    }

    TEST_CASE("yoga mapping: each named mode maps to its Yoga value and unset takes the fallback") {
        CHECK(yogaFlexDirection(FlexDirectionMode::RowReverse, YGFlexDirectionRow) == YGFlexDirectionRowReverse);
        CHECK(yogaFlexDirection(FlexDirectionMode::Column, YGFlexDirectionRow) == YGFlexDirectionColumn);
        CHECK(yogaFlexDirection(FlexDirectionMode::Unset, YGFlexDirectionRow) == YGFlexDirectionRow);

        CHECK(yogaWrap(FlexWrapMode::WrapReverse, YGWrapNoWrap) == YGWrapWrapReverse);
        CHECK(yogaWrap(FlexWrapMode::Unset, YGWrapNoWrap) == YGWrapNoWrap);

        CHECK(yogaJustify(JustifyMode::End, YGJustifyFlexStart) == YGJustifyFlexEnd);
        CHECK(yogaJustify(JustifyMode::SpaceEvenly, YGJustifyFlexStart) == YGJustifySpaceEvenly);
        CHECK(yogaJustify(JustifyMode::Unset, YGJustifyCenter) == YGJustifyCenter);

        CHECK(yogaAlign(AlignMode::Start, YGAlignAuto) == YGAlignFlexStart);
        CHECK(yogaAlign(AlignMode::Baseline, YGAlignAuto) == YGAlignBaseline);
        CHECK(yogaAlign(AlignMode::SpaceAround, YGAlignAuto) == YGAlignSpaceAround);
        CHECK(yogaAlign(AlignMode::Unset, YGAlignStretch) == YGAlignStretch);
    }
}
