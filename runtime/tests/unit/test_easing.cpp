#include <doctest/doctest.h>

#include "render/style/animation/easing.h"
#include "render/style/animation/easing_parser.h"

#include <optional>

namespace creact::test {
    namespace {
        Easing parsed(const char *text) {
            const std::optional<Easing> e = parseEasing(text);
            REQUIRE_MESSAGE(e, text);

            return *e;
        }

        bool rejects(const char *text) {
            return !parseEasing(text);
        }

        struct Reference {
            const char *easing;
            double expected[5];
        };

        constexpr double kInputs[5] = {0.1, 0.25, 0.5, 0.75, 0.9};

        constexpr Reference kCurves[] = {
            {"ease", {0.094796306, 0.408510591, 0.802403388, 0.960458978, 0.994316477}},
            {"ease-in", {0.01702661, 0.093464651, 0.315356813, 0.621861869, 0.839427846}},
            {"ease-out", {0.160572154, 0.378138131, 0.684643187, 0.906535349, 0.98297339}},
            {"ease-in-out", {0.019722454, 0.129161931, 0.5, 0.870838069, 0.980277546}},
            {"cubic-bezier(.2,.8,.2,1)", {0.396693549, 0.767284301, 0.946079462, 0.991108187, 0.998830259}},
            {"cubic-bezier(0.32, 0.72, 0, 1)", {0.269820699, 0.779131248, 0.954809409, 0.992348714, 0.998969203}},
            {"cubic-bezier(0.34, 1.56, 0.64, 1)", {0.403933042, 0.816289199, 1.08740067, 1.05964686, 1.012615579}},
        };
    }

    TEST_CASE("easing: named curves and cubic-bezier() match reference values") {
        for (const Reference &r: kCurves) {
            const Easing e = parsed(r.easing);
            for (int i = 0; i < 5; ++i) {
                INFO(r.easing << " at " << kInputs[i]);
                CHECK(easeApply(e, kInputs[i]) == doctest::Approx(r.expected[i]).epsilon(1e-6));
            }
        }
    }

    TEST_CASE("easing: endpoints are exact and the default is ease") {
        for (const char *name: {"linear", "ease", "ease-in", "ease-out", "ease-in-out", "cubic-bezier(.2,.8,.2,1)"}) {
            const Easing e = parsed(name);
            CHECK(easeApply(e, 0.0) == doctest::Approx(0.0));
            CHECK(easeApply(e, 1.0) == doctest::Approx(1.0));
        }

        CHECK(Easing{} == parsed("ease"));
        CHECK(easeApply(parsed("linear"), 0.37) == doctest::Approx(0.37));
        CHECK(parsed("cubic-bezier(0.25, 0.1, 0.25, 1)") == parsed("ease"));
    }

    TEST_CASE("easing: invalid cubic-bezier x values and junk are rejected") {
        CHECK(rejects("cubic-bezier(1.5, 0, 0, 1)"));
        CHECK(rejects("cubic-bezier(0, 0, -0.1, 1)"));
        CHECK(rejects("cubic-bezier(0, 0, 1)"));
        CHECK(rejects("bouncy"));
        CHECK(rejects("steps(0)"));
        CHECK(rejects("steps(1, jump-none)"));
        CHECK(rejects("steps(2.5)"));
        CHECK(rejects("linear(1)"));
        CHECK(looksLikeEasing("cubic-bezier(9,9,9,9)"));
        CHECK_FALSE(looksLikeEasing("opacity"));
    }

    TEST_CASE("easing: cubic-bezier extrapolates outside [0, 1] along the end tangents") {
        const Easing e = parsed("cubic-bezier(0.5, 1, 0.5, 0)");
        CHECK(easeApply(e, -0.5) == doctest::Approx(-1.0));
        CHECK(easeApply(e, 1.5) == doctest::Approx(2.0));
    }

    TEST_CASE("easing: steps() jumps at the start, end, both or neither per position keyword") {
        const Easing end = parsed("steps(4)");
        CHECK(easeApply(end, 0.0) == doctest::Approx(0.0));
        CHECK(easeApply(end, 0.24) == doctest::Approx(0.0));
        CHECK(easeApply(end, 0.25) == doctest::Approx(0.25));
        CHECK(easeApply(end, 0.99) == doctest::Approx(0.75));
        CHECK(easeApply(end, 1.0) == doctest::Approx(1.0));

        const Easing start = parsed("steps(4, jump-start)");
        CHECK(easeApply(start, 0.0) == doctest::Approx(0.25));
        CHECK(easeApply(start, 0.0, true) == doctest::Approx(0.0));
        CHECK(easeApply(start, 0.5) == doctest::Approx(0.75));
        CHECK(easeApply(start, 1.0) == doctest::Approx(1.0));
        CHECK(parsed("steps(4, start)") == start);

        const Easing none = parsed("steps(5, jump-none)");
        CHECK(easeApply(none, 0.0) == doctest::Approx(0.0));
        CHECK(easeApply(none, 0.2) == doctest::Approx(0.25));
        CHECK(easeApply(none, 0.99) == doctest::Approx(1.0));

        const Easing both = parsed("steps(3, jump-both)");
        CHECK(easeApply(both, 0.0) == doctest::Approx(0.25));
        CHECK(easeApply(both, 0.34) == doctest::Approx(0.5));
        CHECK(easeApply(both, 0.99) == doctest::Approx(0.75));
        CHECK(easeApply(both, 1.0) == doctest::Approx(1.0));

        CHECK(parsed("step-start") == Easing::stepsOf(1, StepPosition::JumpStart));
        CHECK(parsed("step-end") == Easing::stepsOf(1, StepPosition::JumpEnd));
        CHECK(easeApply(parsed("step-end"), 0.999) == doctest::Approx(0.0));
    }

    TEST_CASE("easing: linear() interpolates between points and spreads stops without an input evenly") {
        const Easing simple = parsed("linear(0, 0.25 75%, 1)");
        REQUIRE(simple.points.size() == 3);
        CHECK(easeApply(simple, 0.375) == doctest::Approx(0.125));
        CHECK(easeApply(simple, 0.75) == doctest::Approx(0.25));
        CHECK(easeApply(simple, 0.875) == doctest::Approx(0.625));

        const Easing even = parsed("linear(0, 0.9, 1)");
        CHECK(even.points[1].input == doctest::Approx(0.5));
        CHECK(easeApply(even, 0.25) == doctest::Approx(0.45));

        const Easing flat = parsed("linear(0, 0.5 25% 75%, 1)");
        REQUIRE(flat.points.size() == 4);
        CHECK(easeApply(flat, 0.5) == doctest::Approx(0.5));
        CHECK(easeApply(flat, 0.875) == doctest::Approx(0.75));

        const Easing clamped = parsed("linear(0, 1 60%, 0 40%, 1)");
        CHECK(clamped.points[2].input == doctest::Approx(0.6));

        const Easing bounce = parsed("linear(0, 1.2 80%, 1)");
        CHECK(easeApply(bounce, 0.8) == doctest::Approx(1.2));
        CHECK(easeApply(bounce, 1.1) == doctest::Approx(0.9));
    }

    TEST_CASE("easing: flat cubic-bezier ends extrapolate with slope 1") {
        CHECK(easeApply(parsed("cubic-bezier(0, 0, 0, 0)"), -0.5) == doctest::Approx(-0.5));
        CHECK(easeApply(parsed("cubic-bezier(1, 1, 1, 1)"), 1.5) == doctest::Approx(1.5));
    }

    TEST_CASE("easing: cubic-bezier with y outside [0, 1] overshoots") {
        CHECK(easeApply(parsed("cubic-bezier(0.3, 1.6, 0.6, 1)"), 0.5) > 1.0);
    }

    TEST_CASE("easing: keywords and function names are case-insensitive, trailing junk is rejected") {
        CHECK(parsed("EASE-IN") == parsed("ease-in"));
        CHECK(parsed("Steps(2, Jump-Both)") == Easing::stepsOf(2, StepPosition::JumpBoth));
        CHECK(rejects("steps(2) x"));
        CHECK(rejects("ease x"));
    }

    TEST_CASE("easing: steps() is not clamped outside [0, 1]") {
        const Easing e = parsed("steps(4)");
        CHECK(easeApply(e, -0.5) == doctest::Approx(-0.5));
        CHECK(easeApply(e, 1.5) == doctest::Approx(1.5));
    }

    TEST_CASE("easing: linear() extrapolates past its ends, accepts the percentage first and needs an output per stop") {
        CHECK(easeApply(parsed("linear(0, 1.2 80%, 1)"), -0.4) == doctest::Approx(-0.6));
        CHECK(easeApply(parsed("linear(0 50%, 1 50%, 1)"), 0.25) == doctest::Approx(1.0));
        CHECK(parsed("linear(0, 25% 0.5, 1)") == parsed("linear(0, 0.5 25%, 1)"));
        CHECK(parsed("linear(0, 25% 75% 0.5, 1)") == parsed("linear(0, 0.5 25% 75%, 1)"));
        CHECK(rejects("linear(0, 25% 50%, 1)"));
    }
}
