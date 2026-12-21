#include "layout/animation/animation.h"
#include "layout/animation/animation_timing.h"
#include "render/style/animation/animation_spec.h"
#include "render/style/animator.h"

#include <doctest/doctest.h>

namespace creact::test {
    namespace {
        AnimationSpec spec(const char *text) {
            return composeAnimationSpecs(text, {}).front();
        }

        double progressAt(const char *text, double localMs) {
            const AnimationSpec s = spec(text);
            const AnimationTiming t = computeAnimationTiming(s, s.durationMs, s.delayMs, localMs);
            REQUIRE(t.hasProgress);

            return t.progress;
        }
    }

    TEST_CASE("animation timing: progress follows the direction, a fractional count stops mid-iteration and only fill holds the end") {
        CHECK(progressAt("a 100ms linear", 25.0) == doctest::Approx(0.25));
        CHECK(progressAt("a 100ms linear reverse", 25.0) == doctest::Approx(0.75));
        CHECK(progressAt("a 100ms linear 2 alternate", 125.0) == doctest::Approx(0.75));
        CHECK(progressAt("a 100ms linear 2 alternate-reverse", 25.0) == doctest::Approx(0.75));
        CHECK(progressAt("a 100ms linear 2 alternate-reverse", 125.0) == doctest::Approx(0.25));
        CHECK(progressAt("a 100ms linear 2.5 forwards", 1000.0) == doctest::Approx(0.5));
        CHECK(progressAt("a 100ms linear 3 forwards", 1000.0) == doctest::Approx(1.0));
        CHECK(progressAt("a 100ms linear 2 alternate forwards", 1000.0) == doctest::Approx(0.0));
        CHECK(progressAt("a 100ms linear -40ms", 0.0) == doctest::Approx(0.4));

        const AnimationSpec noFill = spec("a 100ms linear");
        CHECK_FALSE(computeAnimationTiming(noFill, 100, 0, 150).hasProgress);
        const AnimationSpec delayed = spec("a 100ms linear 50ms");
        CHECK(computeAnimationTiming(delayed, 100, 50, 10).phase == MotionPhase::Before);
    }

    TEST_CASE("animation timing: zero duration ends at full progress, zero iterations at none") {
        const AnimationSpec zero = spec("a 0s linear forwards");
        const AnimationTiming t = computeAnimationTiming(zero, 0, 0, 0);
        CHECK(t.phase == MotionPhase::After);
        REQUIRE(t.hasProgress);
        CHECK(t.progress == doctest::Approx(1.0));

        const AnimationSpec none = spec("a 1s linear 0 both");
        const AnimationTiming n = computeAnimationTiming(none, 1000, 0, 10);
        CHECK(n.phase == MotionPhase::After);
        CHECK(n.progress == doctest::Approx(0.0));
    }
}
