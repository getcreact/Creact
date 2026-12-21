#include <doctest/doctest.h>

#include "motion_fixture.h"

#include "render/style/animation/transition_spec.h"

#include <ostream>
#include <string>
#include <vector>

namespace creact::test {
    namespace {
        double durationFor(const std::vector<TransitionSpec> &specs, AnimatableProp prop) {
            const TransitionSpec *spec = findTransitionFor(specs, prop);
            REQUIRE(spec != nullptr);

            return spec->durationMs;
        }
    }

    TEST_CASE("transition: an unknown property animates nothing and warns once") {
        resetTransitionWarningsForTesting();
        MotionTree t;
        auto *box = t.add(t.root, R"({"opacity":0,"transition":"no-such-prop 100ms linear"})");
        t.props(box, R"({"opacity":1})");

        CHECK(box->paint.opacity == doctest::Approx(1.0f));
        CHECK(transitionOf(box, AnimatableProp::Opacity) == nullptr);
        CHECK(transitionWarningCountForTesting() == 1);

        auto *other = t.add(t.root, R"({"opacity":0,"transition":"no-such-prop 100ms linear"})");
        t.props(other, R"({"opacity":1})");
        CHECK(transitionWarningCountForTesting() == 1);
    }

    TEST_CASE("transition: a property that cannot animate is ignored with a warning, not turned into all") {
        resetTransitionWarningsForTesting();
        MotionTree t;
        auto *box = t.add(t.root, R"({"opacity":0,"width":10,"transition":"filter 100ms, width 100ms linear"})");
        t.settle();
        t.props(box, R"({"opacity":1,"width":20})");

        CHECK(transitionOf(box, AnimatableProp::Opacity) == nullptr);
        CHECK(transitionOf(box, AnimatableProp::Width) != nullptr);
        CHECK(transitionWarningCountForTesting() == 1);
    }

    TEST_CASE("transition: the last matching entry wins, 'all' included") {
        const std::vector<TransitionSpec> specs = parseTransitionSpecs("opacity 1s, all 2s, transform 3s");
        REQUIRE(specs.size() == 3);
        CHECK(durationFor(specs, AnimatableProp::Opacity) == doctest::Approx(2000.0));
        CHECK(durationFor(specs, AnimatableProp::Transform) == doctest::Approx(3000.0));
        CHECK(durationFor(specs, AnimatableProp::Width) == doctest::Approx(2000.0));
    }

    TEST_CASE("transition: shorthand names expand, camelCase is accepted, none matches nothing") {
        CHECK(resolveTransitionProperty("inset").count() == 4);
        CHECK(resolveTransitionProperty("backgroundColor") == animatablePropSet({AnimatableProp::BackgroundColor}));
        CHECK(resolveTransitionProperty("max-height") == animatablePropSet({AnimatableProp::MaxHeight}));
        CHECK(resolveTransitionProperty("border-color").count() == 5);
        CHECK(resolveTransitionProperty("--custom").none());
        CHECK(resolveTransitionProperty("display").none());

        const std::vector<TransitionSpec> specs = parseTransitionSpecs("none");
        REQUIRE(specs.size() == 1);
        CHECK(findTransitionFor(specs, AnimatableProp::Opacity) == nullptr);
    }

    TEST_CASE("transition: property names match in any case") {
        CHECK(resolveTransitionProperty("OPACITY") == animatablePropSet({AnimatableProp::Opacity}));
        CHECK(resolveTransitionProperty("Max-Height") == animatablePropSet({AnimatableProp::MaxHeight}));
        CHECK(resolveTransitionProperty("BACKGROUND-COLOR") == animatablePropSet({AnimatableProp::BackgroundColor}));
        CHECK(resolveTransitionProperty("MARGIN").count() == 4);
        CHECK(resolveTransitionProperty("borderTopWidth") == animatablePropSet({AnimatableProp::BorderTopWidth}));
    }

    TEST_CASE("transition: every shorthand group resolves to its longhands") {
        using P = AnimatableProp;
        CHECK(resolveTransitionProperty("background") == animatablePropSet({P::BackgroundColor}));
        CHECK(resolveTransitionProperty("border-width").count() == 5);
        CHECK(resolveTransitionProperty("border").count() == 10);
        CHECK(resolveTransitionProperty("border-top") == animatablePropSet({P::BorderTopColor, P::BorderTopWidth}));
        CHECK(resolveTransitionProperty("border-left") == animatablePropSet({P::BorderLeftColor, P::BorderLeftWidth}));
        CHECK(resolveTransitionProperty("border-top-left-radius") == animatablePropSet({P::BorderRadius}));
        CHECK(resolveTransitionProperty("border-bottom-right-radius") == animatablePropSet({P::BorderRadius}));
        CHECK(resolveTransitionProperty("margin") ==
              animatablePropSet({P::MarginTop, P::MarginRight, P::MarginBottom, P::MarginLeft}));
        CHECK(resolveTransitionProperty("padding") ==
              animatablePropSet({P::PaddingTop, P::PaddingRight, P::PaddingBottom, P::PaddingLeft}));
        CHECK(resolveTransitionProperty("gap") == animatablePropSet({P::RowGap, P::ColumnGap}));
        CHECK(resolveTransitionProperty("grid-gap") == animatablePropSet({P::RowGap, P::ColumnGap}));
        CHECK(resolveTransitionProperty("flex") == animatablePropSet({P::FlexBasis, P::FlexGrow, P::FlexShrink}));
    }

    TEST_CASE("transition: covers follows none, all and the resolved list") {
        TransitionSpec spec;
        spec.props = resolveTransitionProperty("padding");
        CHECK(spec.covers(AnimatableProp::PaddingLeft));
        CHECK_FALSE(spec.covers(AnimatableProp::MarginLeft));

        spec.all = true;
        CHECK(spec.covers(AnimatableProp::MarginLeft));

        spec.none = true;
        CHECK_FALSE(spec.covers(AnimatableProp::PaddingLeft));
    }

    TEST_CASE("transition: coveredProps joins the entries, all covers everything, none nothing") {
        using P = AnimatableProp;
        CHECK(coveredProps(parseTransitionSpecs("opacity 1s, padding-left 2s")) ==
              animatablePropSet({P::Opacity, P::PaddingLeft}));
        CHECK(coveredProps(parseTransitionSpecs("opacity 1s, all 2s")).all());
        CHECK(coveredProps(parseTransitionSpecs("none")).none());
        CHECK(coveredProps({}).none());
    }

    TEST_CASE("transition: easing functions in the shorthand are parsed exactly") {
        const std::vector<TransitionSpec> bezier = parseTransitionSpecs(
            "transform 220ms cubic-bezier(.2,.8,.2,1) 10ms");
        REQUIRE(bezier.size() == 1);
        CHECK(bezier[0].props == animatablePropSet({AnimatableProp::Transform}));
        CHECK(bezier[0].durationMs == doctest::Approx(220.0));
        CHECK(bezier[0].delayMs == doctest::Approx(10.0));
        CHECK(bezier[0].easing == Easing::cubicBezier(0.2, 0.8, 0.2, 1.0));

        const std::vector<TransitionSpec> steps = parseTransitionSpecs("opacity 1s steps(4, jump-start)");
        REQUIRE(steps.size() == 1);
        CHECK(steps[0].easing == Easing::stepsOf(4, StepPosition::JumpStart));
    }

    TEST_CASE("transition: a third time in the shorthand does not replace the delay") {
        const std::vector<TransitionSpec> specs = parseTransitionSpecs("opacity 1s 2s 3s");
        REQUIRE(specs.size() == 1);
        CHECK(specs[0].durationMs == doctest::Approx(1000.0));
        CHECK(specs[0].delayMs == doctest::Approx(2000.0));
    }

    TEST_CASE("transition: a blank entry adds no instant transition of all properties") {
        const std::vector<TransitionSpec> trailing = parseTransitionSpecs("opacity 1s, ");
        REQUIRE(trailing.size() == 1);
        CHECK(findTransitionFor(trailing, AnimatableProp::Opacity)->durationMs == doctest::Approx(1000.0));
        CHECK(parseTransitionSpecs("opacity 1s, , transform 2s").size() == 2);
        CHECK(parseTransitionSpecs("   ").empty());
    }

    TEST_CASE("transition: warnings stop after a fixed number of distinct names") {
        resetTransitionWarningsForTesting();
        for (int i = 0; i < 300; ++i) parseTransitionSpecs("unknown-" + std::to_string(i) + " 1s");

        CHECK(transitionWarningCountForTesting() == 256);
        resetTransitionWarningsForTesting();
    }

    TEST_CASE("transition: separate longhand keys combine") {
        MotionTree t;
        auto *box = t.add(t.root, R"({"opacity":0,"transitionProperty":"opacity, transform",)"
                                  R"("transitionDuration":"100ms","transitionTimingFunction":"linear"})");
        t.props(box, R"({"opacity":1})");
        t.tick(50.0);

        CHECK(box->paint.opacity == doctest::Approx(0.5f));
    }

    TEST_CASE("transition: a longhand overrides that field of the shorthand, lists repeat") {
        TransitionLonghands l;
        l.duration = "300ms";
        const auto specs = composeTransitionSpecs("opacity 1s linear, transform 2s", l);
        REQUIRE(specs.size() == 2);
        CHECK(specs[0].durationMs == doctest::Approx(300.0));
        CHECK(specs[1].durationMs == doctest::Approx(300.0));
        CHECK(specs[0].easing == Easing::linear());

        TransitionLonghands only;
        only.property = "opacity, transform, color";
        only.duration = "1s, 2s";
        const auto repeated = composeTransitionSpecs("", only);
        REQUIRE(repeated.size() == 3);
        CHECK(repeated[2].durationMs == doctest::Approx(1000.0));
        CHECK(repeated[2].easing == Easing{});

        TransitionLonghands durationOnly;
        durationOnly.duration = "150ms";
        const auto all = composeTransitionSpecs("", durationOnly);
        REQUIRE(all.size() == 1);
        CHECK(all[0].all);
    }

    TEST_CASE("transition: a numeric duration longhand counts as milliseconds") {
        MotionTree t;
        auto *box = t.add(
            t.root,
            R"({"opacity":0,"transitionProperty":"opacity","transitionDuration":100,"transitionTimingFunction":"linear"})");
        t.props(box, R"({"opacity":1})");
        t.tick(50.0);

        CHECK(box->paint.opacity == doctest::Approx(0.5f));
    }
}
