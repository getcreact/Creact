#include "render/style/gradient/gradient_parser.h"

#include <doctest/doctest.h>

#include <cmath>
#include <cstddef>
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

        bool isRgb(const creact::Color &color, float r, float g, float b) {
            return nearly(color.r, r) && nearly(color.g, g) && nearly(color.b, b);
        }

        std::string pxStopsBeyondTheLimit() {
            std::string css = "linear-gradient(";
            for (size_t i = 0; i < kMaxGradientStops + 8; ++i) {
                css += (i % 2 ? "blue " : "red ") + std::to_string(i * 10) + "px, ";
            }

            return css + "white 1000px)";
        }
    }

    TEST_CASE("gradient stops: two stops without offsets sit at 0 and 1 with their colours") {
        const GradientSpec spec = parsed("linear-gradient(135deg, #ff0000, #0000ff)");
        REQUIRE(int(spec.stopCount) == 2);
        CHECK(nearly(spec.offsets[0], 0.0f));
        CHECK(nearly(spec.offsets[1], 1.0f));
        CHECK(isRgb(spec.stops[0], 1.0f, 0.0f, 0.0f));
        CHECK(isRgb(spec.stops[1], 0.0f, 0.0f, 1.0f));
    }

    TEST_CASE("gradient stops: rgb() stops parse to their colours") {
        const GradientSpec spec = parsed("linear-gradient(0deg, rgb(255,0,0), rgb(0,0,255))");
        REQUIRE(int(spec.stopCount) == 2);
        CHECK(isRgb(spec.stops[0], 1.0f, 0.0f, 0.0f));
        CHECK(isRgb(spec.stops[1], 0.0f, 0.0f, 1.0f));
    }

    TEST_CASE("gradient stops: percentage offsets map onto 0 to 1") {
        const GradientSpec spec = parsed("linear-gradient(90deg, #f00 0%, #0f0 50%, #00f 100%)");
        REQUIRE(int(spec.stopCount) == 3);
        CHECK(nearly(spec.offsets[0], 0.0f));
        CHECK(nearly(spec.offsets[1], 0.5f));
        CHECK(nearly(spec.offsets[2], 1.0f));
        CHECK(isRgb(spec.stops[1], 0.0f, 1.0f, 0.0f));
    }

    TEST_CASE("gradient stops: a missing middle offset is spread evenly") {
        const GradientSpec spec = parsed("linear-gradient(0deg, #f00, #0f0, #00f)");
        REQUIRE(int(spec.stopCount) == 3);
        CHECK(nearly(spec.offsets[0], 0.0f));
        CHECK(nearly(spec.offsets[1], 0.5f));
        CHECK(nearly(spec.offsets[2], 1.0f));
    }

    TEST_CASE("gradient stops: a single stop is rejected") {
        CHECK(rejects("linear-gradient(#f00)"));
    }

    TEST_CASE("gradient stops: a malformed offset is rejected") {
        CHECK(rejects("linear-gradient(#ff0000 0x10%, #0000ff)"));
    }

    TEST_CASE("gradient stops: exponent notation is accepted in an offset") {
        CHECK(nearly(parsed("linear-gradient(#ff0000 0%, #0000ff 5e1%)").offsets[1], 0.5f));
    }

    TEST_CASE("gradient stops: more than four stops keeps every stop") {
        const GradientSpec spec = parsed("linear-gradient(#f00, #0f0, #00f, #ff0, #0ff)");
        REQUIRE(int(spec.stopCount) == 5);
        CHECK(nearly(spec.offsets[0], 0.0f));
        CHECK(nearly(spec.offsets[2], 0.5f));
        CHECK(nearly(spec.offsets[4], 1.0f));
        CHECK(isRgb(spec.stops[0], 1.0f, 0.0f, 0.0f));
        CHECK(isRgb(spec.stops[4], 0.0f, 1.0f, 1.0f));
    }

    TEST_CASE("gradient stops: a later offset smaller than an earlier one clamps up to it") {
        const GradientSpec spec = parsed("linear-gradient(#f00 50%, #0f0, #00f 20%)");
        CHECK(nearly(spec.offsets[0], 0.5f));
        CHECK(nearly(spec.offsets[1], 0.5f));
        CHECK(nearly(spec.offsets[2], 0.5f));
    }

    TEST_CASE("gradient stops: a real negative offset is not mistaken for a missing one") {
        const GradientSpec spec = parsed("linear-gradient(#f00 -50%, #0f0 -20%, #00f)");
        CHECK(nearly(spec.offsets[0], -0.5f));
        CHECK(nearly(spec.offsets[1], -0.2f));
        CHECK(nearly(spec.offsets[2], 1.0f));
    }

    TEST_CASE("gradient stops: more stops than fit at px offsets keep the first ones and their offsets") {
        const GradientSpec spec = parsed(pxStopsBeyondTheLimit());
        REQUIRE(size_t(spec.stopCount) == kMaxGradientStops);
        CHECK(nearly(spec.offsetPx[1], 10.0f));
        CHECK(nearly(spec.offsetPx[kMaxGradientStops - 1], float((kMaxGradientStops - 1) * 10)));
    }
}
