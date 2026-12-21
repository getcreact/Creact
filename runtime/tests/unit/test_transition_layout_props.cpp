#include <doctest/doctest.h>

#include "motion_fixture.h"

#include "layout/animation/animated_props.h"

#include <yoga/Yoga.h>

namespace creact::test {
    TEST_CASE("transition: layout properties animate and dirty the layout only while running") {
        MotionTree t;
        auto *box = t.add(t.root, R"({"width":10,"height":10,"marginLeft":0,"paddingTop":4,"maxHeight":100,)"
                                  R"("flexBasis":10,"transition":"all 100ms linear"})");
        t.settle();
        t.props(box, R"({"marginLeft":20,"paddingTop":8,"maxHeight":50,"flexBasis":30})");
        t.settle();
        t.tick(50.0);
        CHECK(t.layout.takeDirty());

        const AnimatedValue margin = readAnimatedProp(box, AnimatableProp::MarginLeft);
        CHECK(margin.scalar == doctest::Approx(10.0f));
        CHECK(readAnimatedProp(box, AnimatableProp::PaddingTop).scalar == doctest::Approx(6.0f));
        CHECK(readAnimatedProp(box, AnimatableProp::MaxHeight).scalar == doctest::Approx(75.0f));
        CHECK(readAnimatedProp(box, AnimatableProp::FlexBasis).scalar == doctest::Approx(20.0f));

        t.tick(150.0);
        t.settle();
        t.tick(200.0);
        CHECK_FALSE(t.layout.takeDirty());
    }

    TEST_CASE("transition: right/bottom insets and gaps animate") {
        MotionTree t;
        auto *box = t.add(
            t.root,
            R"({"position":"absolute","right":0,"bottom":10,"rowGap":0,"transition":"inset 100ms linear, gap 100ms linear"})");
        t.props(box, R"({"right":40,"bottom":30,"rowGap":12})");
        t.tick(50.0);

        CHECK(readAnimatedProp(box, AnimatableProp::Right).scalar == doctest::Approx(20.0f));
        CHECK(readAnimatedProp(box, AnimatableProp::Bottom).scalar == doctest::Approx(20.0f));
        CHECK(readAnimatedProp(box, AnimatableProp::RowGap).scalar == doctest::Approx(6.0f));
    }

    TEST_CASE("transition: shorthand padding animates every side and back") {
        MotionTree t;
        auto *box = t.add(t.root, R"({"padding":16,"transition":"padding 100ms linear"})");
        t.settle();
        t.props(box, R"({"padding":32})");
        t.tick(50.0);

        CHECK(readAnimatedProp(box, AnimatableProp::PaddingTop).scalar == doctest::Approx(24.0f));
        CHECK(readAnimatedProp(box, AnimatableProp::PaddingLeft).scalar == doctest::Approx(24.0f));
        t.tick(100.0);
        t.settle();
        CHECK(YGNodeLayoutGetPadding(box->yoga, YGEdgeTop) == doctest::Approx(32.0f));

        t.props(box, R"({"padding":16})");
        t.tick(150.0);
        CHECK(readAnimatedProp(box, AnimatableProp::PaddingBottom).scalar == doctest::Approx(24.0f));
        t.tick(200.0);
        t.settle();
        CHECK(YGNodeLayoutGetPadding(box->yoga, YGEdgeBottom) == doctest::Approx(16.0f));
        CHECK(YGNodeLayoutGetPadding(box->yoga, YGEdgeRight) == doctest::Approx(16.0f));
    }

    TEST_CASE("transition: axis margins, gap and inset shorthands animate their sides") {
        MotionTree t;
        auto *box = t.add(t.root, R"({"position":"absolute","inset":0,"marginX":0,"gap":0,)"
                                  R"("transition":"margin 100ms linear, gap 100ms linear, inset 100ms linear"})");
        t.settle();
        t.props(box, R"({"inset":20,"marginX":40,"gap":10})");
        t.tick(50.0);

        CHECK(readAnimatedProp(box, AnimatableProp::Top).scalar == doctest::Approx(10.0f));
        CHECK(readAnimatedProp(box, AnimatableProp::MarginRight).scalar == doctest::Approx(20.0f));
        CHECK(readAnimatedProp(box, AnimatableProp::MarginTop).scalar == doctest::Approx(0.0f));
        CHECK(readAnimatedProp(box, AnimatableProp::ColumnGap).scalar == doctest::Approx(5.0f));
    }

    TEST_CASE("transition: an unset min-width or gap starts at 0px") {
        MotionTree t;
        auto *box = t.add(t.root,
                          R"({"width":10,"height":10,"transition":"min-width 100ms linear, row-gap 100ms linear"})");
        t.props(box, R"({"minWidth":100,"rowGap":20})");
        t.tick(50.0);

        CHECK(readAnimatedProp(box, AnimatableProp::MinWidth).scalar == doctest::Approx(50.0f));
        CHECK(readAnimatedProp(box, AnimatableProp::RowGap).scalar == doctest::Approx(10.0f));
    }

    TEST_CASE("transition: a zero length adopts the other side's unit") {
        MotionTree t;
        auto *box = t.add(t.root, R"({"width":10,"height":10,"marginLeft":0,"transition":"margin-left 100ms linear"})");
        t.props(box, R"({"marginLeft":"50%"})");
        t.tick(50.0);

        const YGValue margin = YGNodeStyleGetMargin(box->yoga, YGEdgeLeft);
        CHECK(margin.unit == YGUnitPercent);
        CHECK(margin.value == doctest::Approx(25.0f));
    }

    TEST_CASE("transition: margins may overshoot below zero, widths clamp at zero") {
        MotionTree t;
        auto *box = t.add(
            t.root,
            R"J({"width":0,"height":10,"marginLeft":0,)J"
            R"J("transition":"width 100ms cubic-bezier(0.3, -2, 0.7, 1), margin-left 100ms cubic-bezier(0.3, -2, 0.7, 1)"})J");
        t.props(box, R"({"width":100,"marginLeft":100})");
        t.tick(10.0);

        CHECK(readAnimatedProp(box, AnimatableProp::Width).scalar == doctest::Approx(0.0f));
        CHECK(readAnimatedProp(box, AnimatableProp::MarginLeft).scalar < 0.0f);
    }
}
