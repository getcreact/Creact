#include <doctest/doctest.h>

#include "skipped_cases.h"

#include "modules/svg_raster/thorvg_rasterizer.h"
#include "render/svg/svg_rasterizer.h"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace creact::test {
    namespace {
        constexpr const char *kHalfRed = "<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 4 4'>"
                                         "<rect x='0' y='0' width='2' height='4' fill='#ff0000'/></svg>";

        struct Rgba {
            uint8_t r, g, b, a;
        };

        Rgba pixelAt(const std::vector<uint32_t> &rgba, uint32_t width, uint32_t x, uint32_t y) {
            const auto *bytes = reinterpret_cast<const uint8_t *>(&rgba[size_t(y) * width + x]);

            return Rgba{bytes[0], bytes[1], bytes[2], bytes[3]};
        }
    }

    TEST_CASE("svg raster: a rect fills its half of the buffer, straight alpha, RGBA byte order") {
        if (!creact::svgRasterizerAvailable()) CREACT_SKIP_CASE(Svg, "built without CREACT_SVG");

        const std::optional<std::vector<uint32_t>> rgba = creact::rasterizeSvg(kHalfRed, 8, 8);
        REQUIRE(rgba);
        REQUIRE(rgba->size() == 64u);

        const Rgba inside = pixelAt(*rgba, 8, 1, 4);
        CHECK(inside.r == 255);
        CHECK(inside.g == 0);
        CHECK(inside.b == 0);
        CHECK(inside.a == 255);
        CHECK(pixelAt(*rgba, 8, 6, 4).a == 0);
    }

    TEST_CASE("svg raster: stroked paths with a dash offset only paint the visible dash") {
        if (!creact::svgRasterizerAvailable()) CREACT_SKIP_CASE(Svg, "built without CREACT_SVG");

        const std::string markup = "<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 100 10'>"
                                   "<path d='M0,5L100,5' stroke='#00ff00' stroke-width='10' fill='none' "
                                   "stroke-dasharray='50 100' stroke-dashoffset='0'/></svg>";
        const std::optional<std::vector<uint32_t>> rgba = creact::rasterizeSvg(markup, 100, 10);
        REQUIRE(rgba);
        CHECK(pixelAt(*rgba, 100, 20, 5).g == 255);
        CHECK(pixelAt(*rgba, 100, 20, 5).a == 255);
        CHECK(pixelAt(*rgba, 100, 80, 5).a == 0);
    }

    TEST_CASE("svg raster: a box with another aspect ratio fits the drawing like xMidYMid meet") {
        if (!creact::svgRasterizerAvailable()) CREACT_SKIP_CASE(Svg, "built without CREACT_SVG");

        const std::string square = "<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 4 4'>"
                                   "<rect width='4' height='4' fill='#0000ff'/></svg>";
        std::optional<std::vector<uint32_t>> rgba = creact::rasterizeSvg(square, 8, 4);
        REQUIRE(rgba);
        CHECK(pixelAt(*rgba, 8, 0, 2).a == 0);
        CHECK(pixelAt(*rgba, 8, 3, 2).b == 255);
        CHECK(pixelAt(*rgba, 8, 3, 2).a == 255);
        CHECK(pixelAt(*rgba, 8, 7, 2).a == 0);

        const std::string stretched = "<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 4 4' "
                                      "preserveAspectRatio='none'><rect width='4' height='4' fill='#0000ff'/></svg>";
        rgba = creact::rasterizeSvg(stretched, 8, 4);
        REQUIRE(rgba);
        CHECK(pixelAt(*rgba, 8, 0, 2).a == 255);
        CHECK(pixelAt(*rgba, 8, 7, 2).a == 255);
    }

    TEST_CASE("svg raster: malformed or empty markup fails without throwing") {
        CHECK_FALSE(creact::rasterizeSvg("", 4, 4));
        CHECK_FALSE(creact::rasterizeSvg(kHalfRed, 0, 4));
        CHECK_FALSE(creact::rasterizeSvg(kHalfRed, creact::kMaxSvgRasterSide + 1, 4));
    }
}
