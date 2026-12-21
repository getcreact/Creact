#include <doctest/doctest.h>

#include "layout_fixture.h"

#include "layout/yoga/layout_warn.h"

#include <yoga/Yoga.h>

#include <cmath>

namespace creact::test {
    namespace {
        bool hasInsetExpr(const PrimitiveNode *n, InsetSide side) {
            return n->layoutSpec.insets().expr(side) != nullptr;
        }
    }

    TEST_CASE("overflow axes: a visible longhand beside a hidden shorthand axis computes to scroll") {
        LayoutTree f;
        auto *box = f.add(f.root, R"({"overflow":"hidden","overflowX":"visible"})");

        CHECK(box->overflowX == OverflowMode::Scroll);
        CHECK(box->overflowY == OverflowMode::Hidden);
        CHECK(box->overflow == OverflowMode::Scroll);

        f.props(box, R"({"overflowX":null})");

        CHECK(box->overflowX == OverflowMode::Hidden);
        CHECK(box->overflow == OverflowMode::Hidden);
    }

    TEST_CASE("contain: paint clips visible axes and resets cleanly") {
        LayoutTree f;
        auto *box = f.add(f.root, R"({"contain":"paint"})");

        CHECK(box->overflowX == OverflowMode::Clip);
        CHECK(box->overflowY == OverflowMode::Clip);
        CHECK(box->layoutSpec.containPaint);
        CHECK_FALSE(box->layoutSpec.containLayout);

        f.props(box, R"({"contain":null})");

        CHECK(box->overflowX == OverflowMode::Visible);
        CHECK(box->overflowY == OverflowMode::Visible);
        CHECK_FALSE(box->layoutSpec.containPaint);
    }

    TEST_CASE("contain: content and strict set layout and paint, strict warns once about size containment") {
        resetLayoutWarnings();
        LayoutTree f;
        auto *content = f.add(f.root, R"({"contain":"content"})");
        CHECK(content->layoutSpec.containLayout);
        CHECK(content->layoutSpec.containPaint);
        CHECK(layoutWarningCount() == 0);

        auto *strict = f.add(f.root, R"({"contain":"  strict\t"})");
        f.add(f.root, R"({"contain":"strict"})");
        CHECK(strict->layoutSpec.containLayout);
        CHECK(strict->layoutSpec.containPaint);
        CHECK(layoutWarningCount() == 1);
    }

    TEST_CASE("display: contents forces both overflow axes visible") {
        LayoutTree f;
        auto *box = f.add(f.root, R"({"overflow":"hidden","display":"contents"})");

        CHECK(box->overflowX == OverflowMode::Visible);
        CHECK(box->overflowY == OverflowMode::Visible);
        CHECK(box->overflow == OverflowMode::Visible);
    }

    TEST_CASE("flexFlow: direction and wrap in any order, missing parts unset") {
        LayoutTree f;
        auto *box = f.add(f.root, R"({"display":"flex","flexFlow":"wrap row-reverse"})");
        CHECK(box->layoutSpec.flexDirection == FlexDirectionMode::RowReverse);
        CHECK(box->layoutSpec.flexWrap == FlexWrapMode::Wrap);

        f.props(box, R"({"flexFlow":"row"})");
        CHECK(box->layoutSpec.flexDirection == FlexDirectionMode::Row);
        CHECK(box->layoutSpec.flexWrap == FlexWrapMode::Unset);

        f.props(box, R"({"flexFlow":null})");
        CHECK(box->layoutSpec.flexDirection == FlexDirectionMode::Unset);
        CHECK(box->layoutSpec.flexWrap == FlexWrapMode::Unset);
    }

    TEST_CASE("flex factors: numeric strings count, garbage and negative values are ignored with one warning") {
        resetLayoutWarnings();
        LayoutTree f;
        auto *row = f.add(f.root, R"({"display":"flex"})");
        auto *item = f.add(row, R"({"flex":"2","flexGrow":3})");
        CHECK(item->layoutSpec.flex == doctest::Approx(2.0f));
        CHECK(item->layoutSpec.flexGrow == doctest::Approx(3.0f));
        CHECK(layoutWarningCount() == 0);

        f.props(item, R"({"flex":"lots","flexGrow":-1,"flexShrink":-2})");
        CHECK(std::isnan(item->layoutSpec.flex));
        CHECK(std::isnan(item->layoutSpec.flexGrow));
        CHECK(std::isnan(item->layoutSpec.flexShrink));
        CHECK(layoutWarningCount() == 1);
    }

    TEST_CASE("minWidth: auto clears the explicit minimum and yoga's min width") {
        LayoutTree f;
        auto *box = f.add(f.root, R"({"minWidth":40})");
        CHECK(box->layoutSpec.minWidthSet);
        CHECK(YGNodeStyleGetMinWidth(box->yoga).value == doctest::Approx(40.0f));

        f.props(box, R"({"minWidth":"auto"})");
        CHECK_FALSE(box->layoutSpec.minWidthSet);
        CHECK(YGNodeStyleGetMinWidth(box->yoga).unit == YGUnitUndefined);
    }

    TEST_CASE("style to yoga: sticky insets stay out of yoga and come back when the node turns relative") {
        LayoutTree f;
        auto *box = f.add(f.root, R"({"position":"sticky","top":10})");
        CHECK(YGNodeStyleGetPosition(box->yoga, YGEdgeTop).unit == YGUnitUndefined);
        CHECK(hasInsetExpr(box, InsetSide::Top));

        f.props(box, R"({"position":"relative"})");
        CHECK(YGNodeStyleGetPosition(box->yoga, YGEdgeTop).unit == YGUnitPoint);
        CHECK(YGNodeStyleGetPosition(box->yoga, YGEdgeTop).value == doctest::Approx(10.0f));
        CHECK_FALSE(hasInsetExpr(box, InsetSide::Top));

        f.props(box, R"({"position":"sticky"})");
        CHECK(YGNodeStyleGetPosition(box->yoga, YGEdgeTop).unit == YGUnitUndefined);
        CHECK(hasInsetExpr(box, InsetSide::Top));
    }

    TEST_CASE("style to yoga: insets of a positioned node that is not sticky keep no length expression") {
        LayoutTree f;
        auto *box = f.add(f.root, R"J({"position":"absolute","top":5,"left":"calc(10% + 2px)"})J");

        CHECK(YGNodeStyleGetPosition(box->yoga, YGEdgeTop).value == doctest::Approx(5.0f));
        CHECK_FALSE(hasInsetExpr(box, InsetSide::Top));
        CHECK_FALSE(hasInsetExpr(box, InsetSide::Left));
    }

    TEST_CASE("boxSizing: border-box on request, anything else is content-box") {
        LayoutTree f;
        auto *box = f.add(f.root, R"({"boxSizing":"border-box","padding":4})");
        CHECK(YGNodeStyleGetBoxSizing(box->yoga) == YGBoxSizingBorderBox);

        f.props(box, R"({"boxSizing":"padding-box"})");
        CHECK(YGNodeStyleGetBoxSizing(box->yoga) == YGBoxSizingContentBox);
    }

    TEST_CASE("boxSizing: a box without padding or border skips Yoga's content-box sums until it gets one") {
        LayoutTree f;
        auto *box = f.add(f.root, R"({"width":100})");
        CHECK(YGNodeStyleGetBoxSizing(box->yoga) == YGBoxSizingBorderBox);

        f.props(box, R"({"paddingLeft":"10%"})");
        CHECK(YGNodeStyleGetBoxSizing(box->yoga) == YGBoxSizingContentBox);

        f.props(box, R"({"paddingLeft":null,"borderTopWidth":2})");
        CHECK(YGNodeStyleGetBoxSizing(box->yoga) == YGBoxSizingContentBox);

        f.props(box, R"({"borderTopWidth":0})");
        CHECK(YGNodeStyleGetBoxSizing(box->yoga) == YGBoxSizingBorderBox);
    }

    TEST_CASE("style to yoga: a string aspectRatio is a number or a width / height ratio, anything else warns") {
        LayoutTree f;
        resetLayoutWarnings();
        auto *box = f.add(f.root, R"({"aspectRatio":"16 / 9"})");
        CHECK(YGNodeStyleGetAspectRatio(box->yoga) == doctest::Approx(16.0f / 9.0f));

        f.props(box, R"({"aspectRatio":"auto 4/3"})");
        CHECK(YGNodeStyleGetAspectRatio(box->yoga) == doctest::Approx(4.0f / 3.0f));

        f.props(box, R"({"aspectRatio":"1.5"})");
        CHECK(YGNodeStyleGetAspectRatio(box->yoga) == doctest::Approx(1.5f));

        f.props(box, R"({"aspectRatio":"auto"})");
        CHECK(std::isnan(YGNodeStyleGetAspectRatio(box->yoga)));
        CHECK(layoutWarningCount() == 0);

        f.props(box, R"({"aspectRatio":"wide"})");
        CHECK(std::isnan(YGNodeStyleGetAspectRatio(box->yoga)));
        CHECK(layoutWarningCount() == 1);
        resetLayoutWarnings();
    }
}
