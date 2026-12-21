#include <doctest/doctest.h>

#include "render/svg/svg_current_color.h"
#include "render/svg/svg_markup.h"

#include <string>

namespace creact::test {
    TEST_CASE("svg markup: intrinsic size comes from width and height, then the viewBox") {
        CHECK(creact::svgIntrinsicSize("<svg viewBox='0 0 100 50'></svg>").width == doctest::Approx(100.0f));
        CHECK(creact::svgIntrinsicSize("<svg viewBox='0 0 100 50'></svg>").height == doctest::Approx(50.0f));
        CHECK(creact::svgIntrinsicSize("<svg viewBox=\"-20,-30,5090.5,800\"/>").width == doctest::Approx(5090.5f));

        const creact::SvgIntrinsicSize sized = creact::svgIntrinsicSize("<svg width=\"24px\" height=\"12\"></svg>");
        CHECK(sized.width == doctest::Approx(24.0f));
        CHECK(sized.height == doctest::Approx(12.0f));

        const creact::SvgIntrinsicSize oneSide = creact::svgIntrinsicSize("<svg width='40' viewBox='0 0 100 50'/>");
        CHECK(oneSide.width == doctest::Approx(40.0f));
        CHECK(oneSide.height == doctest::Approx(20.0f));

        CHECK_FALSE(creact::svgIntrinsicSize("<svg width='100%' height='100%'/>").known());
        CHECK_FALSE(creact::svgIntrinsicSize("<svgx viewBox='0 0 1 1'/>").known());
        CHECK_FALSE(creact::svgIntrinsicSize("").known());
        CHECK_FALSE(creact::svgIntrinsicSize("<svg width='24 px' height='12'/>").known());
    }

    TEST_CASE("svg markup: currentColor is replaced by the node's color") {
        const std::string markup = "<path fill='currentColor' stroke='currentColor'/>";
        CHECK(creact::usesCurrentColor(markup));
        CHECK(creact::withCurrentColor(markup, Color{1.0f, 0.0f, 0.5f, 1.0f}) ==
              "<path fill='#ff0080' stroke='#ff0080'/>");
        CHECK(creact::withCurrentColor(markup, Color{0.0f, 0.0f, 0.0f, 0.5f}) ==
              "<path fill='rgba(0,0,0,0.500)' stroke='rgba(0,0,0,0.500)'/>");
        CHECK_FALSE(creact::usesCurrentColor("<path fill='red'/>"));
    }

    TEST_CASE("svg markup: currentcolor matches in any letter case") {
        const std::string markup = "<path fill='currentcolor' stroke='CURRENTCOLOR'/>";
        CHECK(creact::usesCurrentColor(markup));
        CHECK(creact::withCurrentColor(markup, Color{1.0f, 0.0f, 0.5f, 1.0f}) ==
              "<path fill='#ff0080' stroke='#ff0080'/>");
    }

    TEST_CASE("svg markup: preserveAspectRatio reads alignment, meet or slice, and none") {
        const creact::SvgFit fallback = creact::svgFit("<svg viewBox='0 0 1 1'/>");
        CHECK_FALSE(fallback.stretch);
        CHECK_FALSE(fallback.slice);
        CHECK(fallback.alignX == doctest::Approx(0.5f));

        const creact::SvgFit corner = creact::svgFit("<svg preserveAspectRatio='xMaxYMin slice'/>");
        CHECK(corner.slice);
        CHECK(corner.alignX == doctest::Approx(1.0f));
        CHECK(corner.alignY == doctest::Approx(0.0f));
        CHECK(creact::svgFit("<svg preserveAspectRatio=\"none\"/>").stretch);
    }

    TEST_CASE("svg markup: a length may carry whitespace around it") {
        const creact::SvgIntrinsicSize size = creact::svgIntrinsicSize("<svg width='24px ' height=' 12 '/>");
        CHECK(size.width == doctest::Approx(24.0f));
        CHECK(size.height == doctest::Approx(12.0f));
    }
}
