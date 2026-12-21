#include "gl_paint_fixture.h"
#include "gl_scene.h"
#include "render/primitive_node.h"
#include "render/style/gradient/gradient_parser.h"

#include <doctest/doctest.h>

#include <optional>
#include <string_view>

namespace creact::test {
    namespace {
        constexpr int kSize = kGlWindowSize;

        PrimitiveNode gradientBox(std::string_view css) {
            PrimitiveNode n = glBox(0, 0, kSize, kSize, kTransparent);
            const std::optional<GradientSpec> gradient = parseGradient(css);
            REQUIRE(gradient);
            n.paint.editDecor().backgroundGradient = *gradient;

            return n;
        }

        void renderGradient(const HiddenGlWindow &gl, std::string_view css) {
            PrimitiveNode root = glBox(0, 0, kSize, kSize, kBackground);
            PrimitiveNode gradient = gradientBox(css);
            adopt(root, gradient);
            renderFrame(gl, root);
        }
    }

    TEST_CASE("GL gradients: a six-stop gradient samples its middle stops") {
        CREACT_GL_OR_SKIP(gl);
        renderGradient(gl, "linear-gradient(90deg, #ff0000 0%, #ff0000 20%, #00ff00 20%, #00ff00 60%, #0000ff 60%, "
                           "#0000ff 100%)");

        checkPixel(pixelAt(gl, 6, 32), kRedPixel);
        checkPixel(pixelAt(gl, 25, 32), kGreenPixel);
        checkPixel(pixelAt(gl, 50, 32), kBluePixel);
    }

    TEST_CASE("GL gradients: a radial gradient with a hard stop is one colour inside the ring, another outside") {
        CREACT_GL_OR_SKIP(gl);
        renderGradient(gl, "radial-gradient(#ff0000 0%, #ff0000 50%, #0000ff 50%, #0000ff 100%)");

        checkPixel(pixelAt(gl, 32, 32), kRedPixel);
        checkPixel(pixelAt(gl, 32, 14), kRedPixel);
        checkPixel(pixelAt(gl, 32, 4), kBluePixel);
        checkPixel(pixelAt(gl, 2, 2), kBluePixel);
    }

    TEST_CASE("GL gradients: a conic gradient turns clockwise from the top, one colour per quadrant") {
        CREACT_GL_OR_SKIP(gl);
        renderGradient(gl,
                       "conic-gradient(#ff0000 0%, #ff0000 25%, #00ff00 25%, #00ff00 50%, #0000ff 50%, #0000ff 75%, "
                       "#ffffff 75%, #ffffff 100%)");

        checkPixel(pixelAt(gl, 48, 16), kRedPixel);
        checkPixel(pixelAt(gl, 48, 48), kGreenPixel);
        checkPixel(pixelAt(gl, 16, 48), kBluePixel);
        checkPixel(pixelAt(gl, 16, 16), kWhitePixel);
    }

    TEST_CASE("GL gradients: a solid fill draws one exact colour, without gradient dither noise") {
        CREACT_GL_OR_SKIP(gl);
        PrimitiveNode root = glBox(0, 0, kSize, kSize, kBackground);
        renderFrame(gl, root);

        for (int x = 0; x < kSize; x += 2) checkPixel(pixelAt(gl, x, 20), kBackgroundPixel, 0);
    }
}
