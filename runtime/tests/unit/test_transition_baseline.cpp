#include <doctest/doctest.h>

#include "motion_fixture.h"

#include "layout/animation/animated_props.h"
#include "layout/animation/transitions.h"

#include <vector>

namespace creact::test {
    namespace {
        std::vector<AnimatableProp> capturedProps(const TransitionBaseline &baseline) {
            std::vector<AnimatableProp> props;
            for (const BaselineProp &base: baseline.props) props.push_back(base.prop);

            return props;
        }

        AnimatablePropSet specCoverage(const PrimitiveNode *node) {
            return coveredProps(node->animator->transitionSpecs);
        }
    }

    TEST_CASE("transition baseline: a stable spec captures only the props it covers") {
        MotionTree t;
        auto *box = t.add(t.root, R"({"opacity":0,"width":10,"transition":"opacity 100ms, padding-left 100ms"})");

        const TransitionBaseline baseline = captureTransitionBaseline(box, nullptr, specCoverage(box));

        CHECK(capturedProps(baseline) == std::vector{AnimatableProp::Opacity, AnimatableProp::PaddingLeft});
    }

    TEST_CASE("transition baseline: a running transition is captured and settled even outside the candidates") {
        MotionTree t;
        auto *box = t.add(t.root, R"({"opacity":0,"transition":"opacity 100ms linear"})");
        t.props(box, R"({"opacity":1})");
        t.tick(50.0);

        const TransitionBaseline baseline = captureTransitionBaseline(box, nullptr, {});

        REQUIRE(baseline.props.size() == 1);
        const BaselineProp &opacity = baseline.props.front();
        CHECK(opacity.prop == AnimatableProp::Opacity);
        CHECK(opacity.inFlight);
        CHECK(opacity.shown.scalar == doctest::Approx(0.5f));
        CHECK(opacity.target.scalar == doctest::Approx(1.0f));
        CHECK(box->paint.opacity == doctest::Approx(1.0f));
    }

    TEST_CASE("transition baseline: 'all' captures every animatable prop") {
        MotionTree t;
        auto *box = t.add(t.root, R"({"opacity":0,"transition":"all 100ms"})");

        CHECK(captureTransitionBaseline(box, nullptr, specCoverage(box)).props.size() == kAnimatablePropCount);
    }

    TEST_CASE("transition baseline: switching the transition to the prop changed in the same update animates it") {
        MotionTree t;
        auto *box = t.add(t.root, R"({"width":0,"height":10,"transition":"opacity 100ms linear"})");
        t.settle();
        t.props(box, R"({"width":100,"transition":"width 100ms linear"})");
        t.tick(50.0);
        t.settle();

        CHECK(box->layout.w == doctest::Approx(50.0f));
    }

    TEST_CASE("transition baseline: swapping to a class with another transition and value animates") {
        MotionTree t;
        REQUIRE(t.loadStyles(R"({"wide":{"opacity":1,"transition":"width 100ms"},
                             "dim":{"opacity":0.2,"transition":"opacity 100ms linear"}})"));
        auto *box = t.add(t.root, R"({"className":["wide"]})");
        t.props(box, R"({"className":["dim"]})");
        t.tick(50.0);

        CHECK(box->paint.opacity == doctest::Approx(0.6f));
    }

    TEST_CASE("transition baseline: with a stable spec a covered prop animates and an uncovered one jumps") {
        MotionTree t;
        auto *box = t.add(t.root, R"({"opacity":0,"width":0,"height":10,"transition":"opacity 100ms linear"})");
        t.settle();
        t.props(box, R"({"opacity":1,"width":100})");
        t.tick(50.0);
        t.settle();

        CHECK(box->paint.opacity == doctest::Approx(0.5f));
        CHECK(box->layout.w == doctest::Approx(100.0f));
        CHECK(transitionOf(box, AnimatableProp::Width) == nullptr);
    }

    TEST_CASE("transition baseline: a stable 'all' transition animates any changed prop") {
        MotionTree t;
        auto *box = t.add(t.root, R"({"opacity":0,"width":0,"height":10,"transition":"all 100ms linear"})");
        t.settle();
        t.props(box, R"({"opacity":1,"width":100})");
        t.tick(50.0);
        t.settle();

        CHECK(box->paint.opacity == doctest::Approx(0.5f));
        CHECK(box->layout.w == doctest::Approx(50.0f));
    }

    TEST_CASE("transition baseline: a shorthand value under a stable longhand spec animates only the covered side") {
        MotionTree t;
        auto *box = t.add(t.root, R"({"padding":0,"transition":"padding-left 100ms linear"})");
        t.settle();
        t.props(box, R"({"padding":20})");
        t.tick(50.0);

        CHECK(readAnimatedProp(box, AnimatableProp::PaddingLeft).scalar == doctest::Approx(10.0f));
        CHECK(readAnimatedProp(box, AnimatableProp::PaddingTop).scalar == doctest::Approx(20.0f));
    }

    TEST_CASE("transition baseline: starting styles animate only the props the spec covers") {
        MotionTree t;
        auto *box = t.add(t.root, R"({"opacity":1,"width":100,"height":10,"starting:opacity":0,"starting:width":0,
                                  "transition":"opacity 100ms linear"})");
        t.tick(50.0);
        t.settle();

        CHECK(box->paint.opacity == doctest::Approx(0.5f));
        CHECK(box->layout.w == doctest::Approx(100.0f));
    }
}
