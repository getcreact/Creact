#include "render/style/animation/animation_spec.h"
#include "render/style/animation/easing.h"

#include <doctest/doctest.h>

namespace creact::test {
    namespace {
        AnimationSpec spec(const char *text) {
            return composeAnimationSpecs(text, {}).front();
        }
    }

    TEST_CASE("animation shorthand: every sub-property is filled, a keyword whose slot is taken becomes the name") {
        const AnimationSpec s = spec("spin 2s cubic-bezier(.2,.8,.2,1) -500ms 2.5 alternate-reverse both paused");
        CHECK(s.name == "spin");
        CHECK(s.durationMs == doctest::Approx(2000.0));
        CHECK(s.delayMs == doctest::Approx(-500.0));
        CHECK(s.easing == Easing::cubicBezier(0.2, 0.8, 0.2, 1.0));
        CHECK(s.iterations == doctest::Approx(2.5));
        CHECK(s.direction == PlaybackDirection::AlternateReverse);
        CHECK(s.fillMode == FillMode::Both);
        CHECK(s.paused);

        CHECK(spec("fade 1s infinite").infinite);
        CHECK(spec("fade 1s 1e30").iterations == doctest::Approx(1e30));
        CHECK(spec("1s linear none none").name == "none");
        CHECK(spec("reverse 1s normal").name == "normal");
    }

    TEST_CASE("animation shorthand: longhands override the shorthand, the name list sets the count") {
        AnimationLonghands l;
        l.name = "fade, slide";
        l.duration = "1s";
        l.direction = "reverse, alternate";
        l.playState = "paused";
        const auto specs = composeAnimationSpecs("", l);
        REQUIRE(specs.size() == 2);
        CHECK(specs[1].name == "slide");
        CHECK(specs[1].durationMs == doctest::Approx(1000.0));
        CHECK(specs[0].direction == PlaybackDirection::Reverse);
        CHECK(specs[1].direction == PlaybackDirection::Alternate);
        CHECK(specs[1].paused);

        AnimationLonghands d;
        d.duration = "3s";
        const auto overridden = composeAnimationSpecs("fade 1s linear, slide 2s", d);
        REQUIRE(overridden.size() == 2);
        CHECK(overridden[0].durationMs == doctest::Approx(3000.0));
        CHECK(overridden[0].easing == Easing::linear());
    }

    TEST_CASE("animation shorthand: each slot is taken once, keywords in any case") {
        const AnimationSpec twice = spec("paused paused 1s");
        CHECK(twice.paused);
        CHECK(twice.name == "paused");

        const AnimationSpec badEasing = spec("x cubic-bezier(2,0,0,1) 1s");
        CHECK(badEasing.name == "x");
        CHECK(badEasing.easing == Easing{});
        CHECK(badEasing.durationMs == doctest::Approx(1000.0));

        CHECK(spec("3 x").iterations == doctest::Approx(3.0));
        CHECK(spec("3 x").name == "x");
        CHECK(spec("x 0.5").iterations == doctest::Approx(0.5));

        const AnimationSpec upper = spec("x 1s INFINITE ALTERNATE BOTH PAUSED EASE-IN");
        CHECK(upper.infinite);
        CHECK(upper.direction == PlaybackDirection::Alternate);
        CHECK(upper.fillMode == FillMode::Both);
        CHECK(upper.paused);
        CHECK(upper.easing == Easing::cubicBezier(0.42, 0.0, 1.0, 1.0));
    }

    TEST_CASE("animation shorthand: a name made of time letters stays a name, a time needs digits") {
        CHECK(spec("s 1s").name == "s");
        CHECK(spec("s 1s").durationMs == doctest::Approx(1000.0));
        CHECK(spec("ms 2s").name == "ms");
        CHECK(spec("1.2.3s 1s").name == "1.2.3s");
        CHECK(spec("-.5s fade").name == "fade");
    }

    TEST_CASE("animation shorthand: the iteration-count list repeats over the names") {
        AnimationLonghands l;
        l.name = "a, b, c";
        l.iterationCount = "infinite, 2";
        const auto specs = composeAnimationSpecs("", l);
        REQUIRE(specs.size() == 3);
        CHECK(specs[0].infinite);
        CHECK_FALSE(specs[1].infinite);
        CHECK(specs[1].iterations == doctest::Approx(2.0));
        CHECK(specs[2].infinite);
    }

    TEST_CASE("animation shorthand: a third time does not replace the delay") {
        const AnimationSpec s = spec("fade 1s 2s 3s");
        CHECK(s.durationMs == doctest::Approx(1000.0));
        CHECK(s.delayMs == doctest::Approx(2000.0));
    }
}
