#include "gl_paint_fixture.h"
#include "gl_scene.h"
#include "render/primitive_node.h"
#include "render/style/clip_path.h"
#include "render/style/paint_effects.h"

#include <doctest/doctest.h>

#include <array>
#include <optional>
#include <string_view>

namespace creact::test {
    namespace {
        constexpr int kSize = kGlWindowSize;
        constexpr int kGreenLuma = 182;

        PrimitiveNode clippedRedBox(std::string_view clipPath) {
            PrimitiveNode n = glBox(0, 0, kSize, kSize, kRed);
            const std::optional<ClipPathSpec> clip = parseClipPath(clipPath);
            REQUIRE(clip);
            n.paint.editFilters().clipPath = *clip;

            return n;
        }

        void renderClippedRedBox(const HiddenGlWindow &gl, std::string_view clipPath) {
            PrimitiveNode root = glBox(0, 0, kSize, kSize, kBackground);
            PrimitiveNode clipped = clippedRedBox(clipPath);
            adopt(root, clipped);
            renderFrame(gl, root);
        }
    }

    TEST_CASE("GL paint: visibility hidden is not drawn but a visible child is") {
        CREACT_GL_OR_SKIP(gl);
        PrimitiveNode root = glBox(0, 0, kSize, kSize, kBackground);
        PrimitiveNode parent = glBox(0, 0, 64, 32, kRed);
        parent.paint.fx.visibility = Visibility::Hidden;
        PrimitiveNode child = glBox(0, 0, 16, 16, kGreen);
        child.paint.fx.visibility = Visibility::Visible;
        adopt(root, parent);
        adopt(parent, child);
        renderFrame(gl, root);

        checkPixel(pixelAt(gl, 40, 20), kBackgroundPixel);
        checkPixel(pixelAt(gl, 8, 8), kGreenPixel);
    }

    TEST_CASE("GL paint: visibility hidden also hides the border and the box shadow") {
        CREACT_GL_OR_SKIP(gl);
        PrimitiveNode root = glBox(0, 0, kSize, kSize, kBackground);
        PrimitiveNode hidden = glBox(16, 16, 32, 32, kGreen);
        hidden.paint.borderWidth = 4.0f;
        hidden.paint.borderColor = kRed;
        addBlackShadow(hidden, 0.0f, 8.0f, false);
        hidden.paint.fx.visibility = Visibility::Hidden;
        adopt(root, hidden);
        renderFrame(gl, root);

        checkPixel(pixelAt(gl, 32, 32), kBackgroundPixel);
        checkPixel(pixelAt(gl, 17, 32), kBackgroundPixel);
        checkPixel(pixelAt(gl, 11, 32), kBackgroundPixel);
    }

    TEST_CASE("GL paint: a grayscale filter and a difference blend composite through effect layers") {
        CREACT_GL_OR_SKIP(gl);
        PrimitiveNode root = glBox(0, 0, kSize, kSize, kRed);
        PrimitiveNode gray = glBox(0, 0, 32, 64, kGreen);
        REQUIRE(parseFilterList("grayscale(1)", &gray.paint.editFilters().filter));
        PrimitiveNode diff = glBox(32, 0, 32, 64, kWhite);
        diff.paint.blendMode = BlendMode::Difference;
        adopt(root, gray);
        adopt(root, diff);
        renderFrame(gl, root);

        checkPixel(pixelAt(gl, 16, 32), {kGreenLuma, kGreenLuma, kGreenLuma}, 12);
        checkPixel(pixelAt(gl, 48, 32), {0, 255, 255});
    }

    TEST_CASE("GL paint: chained filters apply in order, as one layer over the backdrop") {
        CREACT_GL_OR_SKIP(gl);
        PrimitiveNode root = glBox(0, 0, kSize, kSize, kBackground);
        PrimitiveNode faded = glBox(0, 0, kSize, kSize, kGreen);
        REQUIRE(parseFilterList("grayscale(1) opacity(0.5)", &faded.paint.editFilters().filter));
        adopt(root, faded);
        renderFrame(gl, root);

        const std::array<int, 3> halfGrayOverBackground{
            (kGreenLuma + 10) / 2, (kGreenLuma + 20) / 2, (kGreenLuma + 30) / 2
        };
        checkPixel(pixelAt(gl, 32, 32), halfGrayOverBackground, 6);
    }

    TEST_CASE("GL paint: a multiply blend of green over red is black and the backdrop beside it is untouched") {
        CREACT_GL_OR_SKIP(gl);
        PrimitiveNode root = glBox(0, 0, kSize, kSize, kRed);
        PrimitiveNode multiplied = glBox(0, 0, 32, 64, kGreen);
        multiplied.paint.blendMode = BlendMode::Multiply;
        adopt(root, multiplied);
        renderFrame(gl, root);

        checkPixel(pixelAt(gl, 16, 32), kBlackPixel);
        checkPixel(pixelAt(gl, 48, 32), kRedPixel);
    }

    TEST_CASE("GL paint: a backdrop filter blurs what is behind, inside the element only") {
        CREACT_GL_OR_SKIP(gl);
        PrimitiveNode root = glBox(0, 0, kSize, kSize, kRed);
        PrimitiveNode right = glBox(32, 0, 32, 64, kGreen);
        PrimitiveNode glass = glBox(16, 16, 32, 32, kTransparent);
        REQUIRE(parseFilterList("blur(6px)", &glass.paint.editFilters().backdrop));
        adopt(root, right);
        adopt(root, glass);
        renderFrame(gl, root);

        checkPixel(pixelAt(gl, 32, 32), {127, 127, 0}, 45);
        const std::array<int, 3> redSide = pixelAt(gl, 24, 32);
        CHECK(redSide[0] > 150);
        CHECK(redSide[1] > 8);
        CHECK(redSide[1] < redSide[0]);
        CHECK(redSide[2] <= 3);
        checkPixel(pixelAt(gl, 32, 4), kGreenPixel);
        checkPixel(pixelAt(gl, 31, 4), kRedPixel);
    }

    TEST_CASE("GL paint: a circle clip path masks the element") {
        CREACT_GL_OR_SKIP(gl);
        renderClippedRedBox(gl, "circle(50% at 50% 50%)");

        checkPixel(pixelAt(gl, 32, 32), kRedPixel);
        checkPixel(pixelAt(gl, 2, 2), kBackgroundPixel);
    }

    TEST_CASE("GL paint: an inset clip path cuts the same margin off every side") {
        CREACT_GL_OR_SKIP(gl);
        renderClippedRedBox(gl, "inset(8px)");

        checkPixel(pixelAt(gl, 32, 32), kRedPixel);
        checkPixel(pixelAt(gl, 10, 10), kRedPixel);
        checkPixel(pixelAt(gl, 5, 32), kBackgroundPixel);
        checkPixel(pixelAt(gl, 32, 58), kBackgroundPixel);
    }

    TEST_CASE("GL paint: a polygon clip path keeps the triangle and drops both upper corners") {
        CREACT_GL_OR_SKIP(gl);
        renderClippedRedBox(gl, "polygon(50% 0, 100% 100%, 0 100%)");

        checkPixel(pixelAt(gl, 32, 40), kRedPixel);
        checkPixel(pixelAt(gl, 32, 60), kRedPixel);
        checkPixel(pixelAt(gl, 4, 4), kBackgroundPixel);
        checkPixel(pixelAt(gl, 59, 4), kBackgroundPixel);
    }
}
