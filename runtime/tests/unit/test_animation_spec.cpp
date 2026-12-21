#include "diagnostics/log.h"
#include "render/style/animation/animation_spec.h"
#include "render/style/animation/easing.h"

#include <doctest/doctest.h>

#include <optional>
#include <string>
#include <vector>

namespace creact::test {
    TEST_CASE("animation spec: a comma-separated shorthand splits into its parts") {
        const std::optional<AnimationSpec> parsed = parseAnimationSpec("fadeIn,2s,linear,3");
        REQUIRE(parsed);
        CHECK(parsed->name == "fadeIn");
        CHECK(parsed->durationMs == doctest::Approx(2000.0));
        CHECK(parsed->easing == Easing::linear());
        CHECK(parsed->iterations == 3);
        CHECK_FALSE(parsed->infinite);
    }

    TEST_CASE("animation spec: a long iteration count is parsed, not dropped") {
        const std::string shorthand = "fadeIn 1s " + std::string(40, '0') + "4";
        const std::optional<AnimationSpec> parsed = parseAnimationSpec(shorthand);
        REQUIRE(parsed);
        CHECK(parsed->name == "fadeIn");
        CHECK(parsed->iterations == 4);
    }

    TEST_CASE("animation spec: an empty name or none in any case means no animation") {
        AnimationSpec spec;
        CHECK(spec.isNone());

        for (const char *none: {"none", "NONE", "None"}) {
            spec.name = none;
            CHECK(spec.isNone());
        }
        for (const char *named: {"nonex", "fade"}) {
            spec.name = named;
            CHECK_FALSE(spec.isNone());
        }
        CHECK_FALSE(parseAnimationSpec("none 1s"));
    }

    TEST_CASE("animation spec: an unsupported easing falls back to ease with a warning, like transitions") {
        diag::resetWarnOnce("animation:");
        const std::optional<AnimationSpec> parsed = parseAnimationSpec("fadeIn 1s steps(0)");
        REQUIRE(parsed);
        CHECK(parsed->easing == Easing{});
        CHECK(diag::warnOnceCount("animation:") == 1);

        AnimationLonghands longhands;
        longhands.name = "fadeIn";
        longhands.timingFunction = "cubic-bezier(1)";
        const std::vector<AnimationSpec> specs = composeAnimationSpecs("", longhands);
        REQUIRE(specs.size() == 1);
        CHECK(specs[0].easing == Easing{});
        CHECK(diag::warnOnceCount("animation:") == 2);
        diag::resetWarnOnce("animation:");
    }
}
