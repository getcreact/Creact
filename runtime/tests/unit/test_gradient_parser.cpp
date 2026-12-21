#include "render/style/css_angle.h"
#include "render/style/gradient/gradient_parser.h"

#include <doctest/doctest.h>

#include <cmath>
#include <optional>
#include <string>
#include <string_view>

namespace creact::test {
    namespace {
        constexpr float kTolerance = 1e-3f;

        bool nearly(float a, float b) {
            return std::fabs(a - b) <= kTolerance;
        }

        GradientSpec parsed(std::string_view css) {
            const std::optional<GradientSpec> spec = parseGradient(css);
            REQUIRE(spec);

            return *spec;
        }

        bool rejects(std::string_view css) {
            return !parseGradient(css);
        }

        bool pointsAt(const GradientSpec &spec, float degrees) {
            const float radians = degrees * kPi / 180.0f;

            return nearly(spec.directionX, std::sin(radians)) && nearly(spec.directionY, -std::cos(radians));
        }
    }

    TEST_CASE("gradient parser: an explicit angle sets the direction of a linear gradient") {
        const GradientSpec spec = parsed("linear-gradient(135deg, #ff0000, #0000ff)");
        CHECK(spec.mode == GradientMode::Linear);
        CHECK(pointsAt(spec, 135.0f));
    }

    TEST_CASE("gradient parser: a linear gradient without an angle points down") {
        CHECK(pointsAt(parsed("linear-gradient(#f00, #00f)"), 180.0f));
    }

    TEST_CASE("gradient parser: to right points the direction along x") {
        CHECK(pointsAt(parsed("linear-gradient(to right, #f00, #0f0)"), 90.0f));
    }

    TEST_CASE("gradient parser: to bottom right points the direction at 135 degrees") {
        CHECK(pointsAt(parsed("linear-gradient(to bottom right, #fff, #000)"), 135.0f));
    }

    TEST_CASE("gradient parser: a turn angle sets the direction") {
        CHECK(pointsAt(parsed("linear-gradient(0.25turn, #f00, #00f)"), 90.0f));
    }

    TEST_CASE("gradient parser: angle units are case-insensitive") {
        CHECK(pointsAt(parsed("linear-gradient(135DEG, #ff0000, #0000ff)"), 135.0f));
        CHECK(pointsAt(parsed("linear-gradient(0.25Turn, #ff0000, #0000ff)"), 90.0f));
    }

    TEST_CASE("gradient parser: hex-float and non-finite angles are rejected") {
        CHECK(rejects("linear-gradient(0x10deg, #ff0000, #0000ff)"));
        CHECK(rejects("linear-gradient(1e400deg, #ff0000, #0000ff)"));
    }

    TEST_CASE("gradient parser: a unitless angle other than 0 is rejected") {
        CHECK(rejects("linear-gradient(45, red, blue)"));
        CHECK(pointsAt(parsed("linear-gradient(0, red, blue)"), 0.0f));
    }

    TEST_CASE("gradient parser: a to direction needs one or two different, non-opposite sides") {
        CHECK(rejects("linear-gradient(to top bottom, red, blue)"));
        CHECK(rejects("linear-gradient(to left left, red, blue)"));
        CHECK(rejects("linear-gradient(to top left right, red, blue)"));
        CHECK(rejects("linear-gradient(to, red, blue)"));
        CHECK(nearly(parsed("linear-gradient(to right top, red, blue)").angleDeg, 45.0f));
    }

    TEST_CASE("gradient parser: a radial gradient is centered in its box by default") {
        const GradientSpec spec = parsed("radial-gradient(#f00, #00f)");
        CHECK(spec.mode == GradientMode::Radial);
        CHECK(nearly(spec.centerX.percent / 100.0f, 0.5f));
        CHECK(nearly(spec.centerY.percent / 100.0f, 0.5f));
    }

    TEST_CASE("gradient parser: a radial at position sets the center") {
        const GradientSpec spec = parsed("radial-gradient(circle at 25% 75%, #f00 0%, #0f0 100%)");
        CHECK(spec.mode == GradientMode::Radial);
        CHECK(nearly(spec.centerX.percent / 100.0f, 0.25f));
        CHECK(nearly(spec.centerY.percent / 100.0f, 0.75f));
    }

    TEST_CASE("gradient parser: radial at center centers at the middle of the box") {
        const GradientSpec spec = parsed("radial-gradient(circle at center, #fff, #000)");
        CHECK(nearly(spec.centerX.percent / 100.0f, 0.5f));
        CHECK(nearly(spec.centerY.percent / 100.0f, 0.5f));
    }

    TEST_CASE("gradient parser: radial at top right centers on that corner") {
        const GradientSpec spec = parsed("radial-gradient(circle at top right, #fff, #000)");
        CHECK(nearly(spec.centerX.percent / 100.0f, 1.0f));
        CHECK(nearly(spec.centerY.percent / 100.0f, 0.0f));
    }

    TEST_CASE("gradient parser: non-ASCII keyword bytes are rejected cleanly") {
        CHECK(rejects("radial-gradient(at \xC3\xA9, #ff0000, #0000ff)"));
    }

    TEST_CASE("gradient parser: unknown gradient functions are rejected and conic is accepted") {
        CHECK(rejects("spiral-gradient(#f00, #00f)"));
        CHECK(parsed("conic-gradient(#f00, #00f)").mode == GradientMode::Conic);
    }

    TEST_CASE("gradient parser: malformed input is rejected") {
        CHECK(rejects("linear-gradient"));
        CHECK(rejects("linear-gradient("));
        CHECK(rejects("not a gradient"));
        CHECK(rejects(""));
    }

    TEST_CASE("gradient parser: an empty argument rejects the gradient") {
        CHECK(rejects("linear-gradient(red, , blue)"));
        CHECK(rejects("linear-gradient(red, blue,)"));
        CHECK(rejects("linear-gradient(, red, blue)"));
    }

    TEST_CASE("gradient parser: a radial size needs one length for a circle and two for an ellipse") {
        CHECK(rejects("radial-gradient(ellipse 10px, red, blue)"));
        CHECK(rejects("radial-gradient(circle 10px 20px, red, blue)"));
        CHECK(rejects("radial-gradient(circle 10%, red, blue)"));
        const GradientSpec circle = parsed("radial-gradient(10px, red, blue)");
        CHECK(circle.circle);
        CHECK(circle.size == creact::RadialSize::Explicit);
        const GradientSpec ellipse = parsed("radial-gradient(ellipse 10px 20%, red, blue)");
        CHECK_FALSE(ellipse.circle);
        CHECK(nearly(ellipse.sizeY.percent, 20.0f));
    }

    TEST_CASE("gradient parser: a radial shape takes each part once and no negative size") {
        CHECK(rejects("radial-gradient(circle circle, red, blue)"));
        CHECK(rejects("radial-gradient(closest-side farthest-side, red, blue)"));
        CHECK(rejects("radial-gradient(closest-side 10px, red, blue)"));
        CHECK(rejects("radial-gradient(-10px, red, blue)"));
        const GradientSpec spec = parsed("radial-gradient(circle closest-side at 30px 50%, red, blue)");
        CHECK(spec.circle);
        CHECK(spec.size == creact::RadialSize::ClosestSide);
    }

    TEST_CASE("gradient parser: the text after the closing parenthesis is handed back") {
        std::string_view rest;
        REQUIRE(parseGradient("linear-gradient(red, blue)  no-repeat ", &rest));
        CHECK(std::string(rest) == "no-repeat");
    }
}
