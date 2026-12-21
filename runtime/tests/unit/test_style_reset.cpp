#include <doctest/doctest.h>

#include "layout_fixture.h"

#include <yoga/Yoga.h>

#include <memory>

namespace creact::test {
    namespace {
        bool sameYogaValue(YGValue a, YGValue b) {
            if (a.unit != b.unit) return false;
            if (a.unit == YGUnitPoint || a.unit == YGUnitPercent) return a.value == b.value;

            return true;
        }
    }

    TEST_CASE("style reset: null on the scalar layout keys restores an unstyled geometry") {
        LayoutTree pristine;
        auto *untouched = pristine.add(pristine.root);
        pristine.settle();

        LayoutTree f;
        auto *box = f.add(f.root);
        f.props(box, R"({"width":120,"height":60,"minWidth":40,"maxWidth":200,)"
                     R"("minHeight":10,"maxHeight":90,"flexGrow":3,"flexBasis":30,)"
                     R"("margin":7,"padding":5,"top":9,"left":11,"aspectRatio":2,"gap":6})");
        f.settle();
        REQUIRE(box->layout.w != doctest::Approx(untouched->layout.w));
        REQUIRE(box->layout.h != doctest::Approx(untouched->layout.h));

        f.props(box, R"({"width":null,"height":null,"minWidth":null,"maxWidth":null,)"
                     R"("minHeight":null,"maxHeight":null,"flexGrow":null,"flexBasis":null,)"
                     R"("margin":null,"padding":null,"top":null,"left":null,)"
                     R"("aspectRatio":null,"gap":null})");
        f.settle();

        CHECK(box->layout.x == doctest::Approx(untouched->layout.x));
        CHECK(box->layout.y == doctest::Approx(untouched->layout.y));
        CHECK(box->layout.w == doctest::Approx(untouched->layout.w));
        CHECK(box->layout.h == doctest::Approx(untouched->layout.h));
    }

    TEST_CASE("style reset: null on the enum layout keys restores the Yoga defaults") {
        LayoutTree f;
        auto *box = f.add(f.root);
        f.props(box, R"({"width":200,"height":100})");
        auto *a = f.add(box);
        auto *b = f.add(box);
        f.props(a, R"({"height":20})");
        f.props(b, R"({"height":20})");
        f.settle();

        const float ax = a->layout.x;
        const float ay = a->layout.y;
        const float aw = a->layout.w;
        const float bx = b->layout.x;
        const float by = b->layout.y;
        const float bw = b->layout.w;
        REQUIRE(aw == doctest::Approx(200.0f));
        REQUIRE(by == doctest::Approx(20.0f));

        f.props(box, R"({"flexDirection":"row","justifyContent":"center",)"
                     R"("alignItems":"center","alignContent":"center","flexWrap":"wrap"})");
        f.props(a, R"({"alignSelf":"flex-end","position":"absolute"})");
        f.settle();
        REQUIRE(a->layout.w != doctest::Approx(aw));

        f.props(box, R"({"flexDirection":null,"justifyContent":null,"alignItems":null,)"
                     R"("alignContent":null,"flexWrap":null})");
        f.props(a, R"({"alignSelf":null,"position":null})");
        f.settle();

        CHECK(a->layout.x == doctest::Approx(ax));
        CHECK(a->layout.y == doctest::Approx(ay));
        CHECK(a->layout.w == doctest::Approx(aw));
        CHECK(b->layout.x == doctest::Approx(bx));
        CHECK(b->layout.y == doctest::Approx(by));
        CHECK(b->layout.w == doctest::Approx(bw));
    }

    TEST_CASE("style reset: null restores display and overflow") {
        LayoutTree f;
        auto *box = f.add(f.root);
        f.props(box, R"({"width":50,"height":40})");
        f.settle();
        REQUIRE(box->layout.w == doctest::Approx(50.0f));

        f.props(box, R"({"display":"none","overflow":"hidden"})");
        f.settle();
        CHECK(box->layout.w == doctest::Approx(0.0f));
        CHECK(box->overflow == OverflowMode::Hidden);

        f.props(box, R"({"display":null,"overflow":null})");
        f.settle();
        CHECK(box->layout.w == doctest::Approx(50.0f));
        CHECK(box->overflow == OverflowMode::Visible);
    }

    TEST_CASE("style reset: flexShrink returns to the CSS default of 1") {
        LayoutTree f;
        auto *row = f.add(f.root);
        f.props(row, R"({"width":100,"height":50,"display":"flex","flexDirection":"row"})");
        auto *a = f.add(row);
        auto *b = f.add(row);
        f.props(a, R"({"width":80,"height":10})");
        f.props(b, R"({"width":80,"height":10})");
        f.settle();
        REQUIRE(a->layout.w == doctest::Approx(50.0f));

        f.props(a, R"({"flexShrink":0})");
        f.settle();
        REQUIRE(a->layout.w == doctest::Approx(80.0f));

        f.props(a, R"({"flexShrink":null})");
        f.settle();
        CHECK(a->layout.w == doctest::Approx(50.0f));
    }

    TEST_CASE("style reset: an unparseable string is still a no-op, unlike null") {
        LayoutTree f;
        auto *box = f.add(f.root);
        f.props(box, R"({"width":70,"height":30})");
        f.settle();
        REQUIRE(box->layout.w == doctest::Approx(70.0f));

        f.props(box, R"({"width":"not-a-length"})");
        f.settle();
        CHECK(box->layout.w == doctest::Approx(70.0f));

        f.props(box, R"({"width":null})");
        f.settle();
        CHECK(box->layout.w != doctest::Approx(70.0f));
    }

    TEST_CASE("style reset: null cancels an in-flight layout transition") {
        for (int keepSpec = 0; keepSpec < 2; ++keepSpec) {
            INFO("transition prop kept = " << keepSpec);
            LayoutTree f;
            auto *box = f.add(f.root);
            auto *untouched = f.add(f.root);
            f.props(box, R"({"width":100,"height":20,"transition":"width 1000ms linear"})");
            f.props(untouched, R"({"height":20})");
            f.settle();
            REQUIRE(box->layout.w == doctest::Approx(100.0f));

            f.props(box, R"({"width":300,"height":20,"transition":"width 1000ms linear"})");
            f.settle();
            REQUIRE(box->layout.w == doctest::Approx(300.0f));
            REQUIRE(f.layout.tickAnimations(0.0));

            f.props(box, keepSpec ? R"({"width":null,"height":20,"transition":"width 1000ms linear"})"
                                  : R"({"width":null,"height":20,"transition":null})");
            f.settle();
            REQUIRE(box->layout.w == doctest::Approx(untouched->layout.w));

            f.layout.tickAnimations(1.0e9);
            f.settle();

            CHECK(box->layout.w == doctest::Approx(untouched->layout.w));
            CHECK(box->layout.w != doctest::Approx(300.0f));
        }
    }

    TEST_CASE("style reset: a null reset lands on a freshly-created Yoga node's style") {
        const std::unique_ptr<YGNode, decltype(&YGNodeFree)> node{YGNodeNew(), &YGNodeFree};
        const YGNodeConstRef pristine = node.get();

        CHECK(YGNodeStyleGetWidth(pristine).unit == YGUnitAuto);
        CHECK(YGNodeStyleGetHeight(pristine).unit == YGUnitAuto);
        CHECK(YGNodeStyleGetPosition(pristine, YGEdgeTop).unit == YGUnitUndefined);
        CHECK(YGNodeStyleGetPosition(pristine, YGEdgeLeft).unit == YGUnitUndefined);

        LayoutTree f;
        auto *box = f.add(f.root);
        f.props(box, R"({"width":120,"height":60,"top":9,"left":11,"position":"relative"})");
        REQUIRE(YGNodeStyleGetWidth(box->yoga).unit == YGUnitPoint);

        f.props(box, R"({"width":null,"height":null,"top":null,"left":null})");

        CHECK(sameYogaValue(YGNodeStyleGetWidth(box->yoga), YGNodeStyleGetWidth(pristine)));
        CHECK(sameYogaValue(YGNodeStyleGetHeight(box->yoga), YGNodeStyleGetHeight(pristine)));
        CHECK(sameYogaValue(YGNodeStyleGetPosition(box->yoga, YGEdgeTop), YGNodeStyleGetPosition(pristine, YGEdgeTop)));
        CHECK(
            sameYogaValue(YGNodeStyleGetPosition(box->yoga, YGEdgeLeft), YGNodeStyleGetPosition(pristine, YGEdgeLeft)));
    }
}
