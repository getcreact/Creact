#include "render/style/animation/css_time.h"
#include "render/style/animation/easing.h"
#include "render/style/animation/transition_spec.h"

#include <doctest/doctest.h>

#include <ostream>
#include <string>
#include <vector>

namespace creact::test {
    namespace {
        struct Timing {
            double durationMs = 0.0;
            double delayMs = 0.0;
        };
    }

    TEST_CASE("css time: a long numeric literal is parsed, not dropped") {
        const std::string text = std::string(40, '0') + "250ms";
        CHECK(parseTime(text) == doctest::Approx(250.0));
    }

    TEST_CASE("css time: hex-float and non-finite durations parse as zero") {
        CHECK(parseTime("0x10ms") == doctest::Approx(0.0));
        CHECK(parseTime("1e400s") == doctest::Approx(0.0));
    }

    TEST_CASE("css time: units match in any case") {
        CHECK(isTimeToken("1S"));
        CHECK(isTimeToken("250MS"));
        CHECK(parseTime("1S") == doctest::Approx(1000.0));
        CHECK(parseTime("250Ms") == doctest::Approx(250.0));
    }

    TEST_CASE("css time: a time token needs digits before its unit") {
        CHECK(isTimeToken("-.5s"));
        CHECK_FALSE(isTimeToken("ms"));
        CHECK_FALSE(isTimeToken("1.2.3s"));
        CHECK_FALSE(isTimeToken("12"));
    }

    TEST_CASE("css time: the first time is the duration, the second the delay, later ones are ignored") {
        Timing timing;
        assignTime(timing, 0, 1000.0);
        assignTime(timing, 1, -2000.0);
        assignTime(timing, 2, 3000.0);
        CHECK(timing.durationMs == doctest::Approx(1000.0));
        CHECK(timing.delayMs == doctest::Approx(-2000.0));

        assignTime(timing, 0, -500.0);
        CHECK(timing.durationMs == doctest::Approx(0.0));
    }

    TEST_CASE("css time: a transition reads seconds and milliseconds for its duration and delay") {
        const std::vector<TransitionSpec> specs = parseTransitionSpecs("opacity 0.25s 100ms ease-in");
        REQUIRE(specs.size() == 1);
        const TransitionSpec &spec = specs[0];
        CHECK(spec.props == animatablePropSet({AnimatableProp::Opacity}));
        CHECK_FALSE(spec.all);
        CHECK(spec.durationMs == doctest::Approx(250.0));
        CHECK(spec.delayMs == doctest::Approx(100.0));
        CHECK(spec.easing == Easing::cubicBezier(0.42, 0.0, 1.0, 1.0));
    }
}
