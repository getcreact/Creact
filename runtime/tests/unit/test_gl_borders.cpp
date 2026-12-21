#include "gl_paint_fixture.h"
#include "gl_scene.h"
#include "render/primitive_node.h"
#include "render/style/paint_effects.h"

#include <doctest/doctest.h>

#include <array>

namespace creact::test {
    namespace {
        constexpr int kSize = kGlWindowSize;

        PrimitiveNode borderedBox(float x, float y, float w, float h, float borderWidth, BorderStyle style) {
            PrimitiveNode n = glBox(x, y, w, h, kTransparent);
            n.paint.borderWidth = borderWidth;
            n.paint.borderColor = kRed;
            for (BorderStyle &side: n.paint.fx.borderStyle) side = style;

            return n;
        }

        bool isRed(const std::array<int, 3> &pixel) {
            return pixel[0] > 200 && pixel[1] < 40;
        }

        bool isDark(const std::array<int, 3> &pixel) {
            return pixel[0] < 40;
        }
    }

    TEST_CASE("GL borders: border-style none draws nothing and dashed alternates along the side") {
        CREACT_GL_OR_SKIP(gl);
        PrimitiveNode root = glBox(0, 0, kSize, kSize, kBackground);
        PrimitiveNode hidden = borderedBox(4, 4, 24, 24, 6.0f, BorderStyle::None);
        PrimitiveNode dashed = borderedBox(4, 34, 56, 26, 2.0f, BorderStyle::Dashed);
        adopt(root, hidden);
        adopt(root, dashed);
        renderFrame(gl, root);

        checkPixel(pixelAt(gl, 6, 15), kBackgroundPixel);
        int red = 0;
        int dark = 0;
        for (int x = 6; x < 58; ++x) {
            const std::array<int, 3> pixel = pixelAt(gl, x, 34);
            if (isRed(pixel)) ++red;
            if (isDark(pixel)) ++dark;
        }

        CHECK(red > 8);
        CHECK(dark > 8);
    }

    TEST_CASE("GL borders: dotted draws round dots one border width apart and double draws two lines with a gap") {
        CREACT_GL_OR_SKIP(gl);
        PrimitiveNode root = glBox(0, 0, kSize, kSize, kBackground);
        PrimitiveNode dotted = borderedBox(4, 4, 56, 24, 4.0f, BorderStyle::Dotted);
        PrimitiveNode doubled = borderedBox(4, 34, 56, 26, 6.0f, BorderStyle::Double);
        adopt(root, dotted);
        adopt(root, doubled);
        renderFrame(gl, root);

        checkPixel(pixelAt(gl, 20, 5), kRedPixel);
        checkPixel(pixelAt(gl, 24, 5), kBackgroundPixel);
        checkPixel(pixelAt(gl, 28, 5), kRedPixel);

        checkPixel(pixelAt(gl, 5, 47), kRedPixel);
        checkPixel(pixelAt(gl, 7, 47), kBackgroundPixel);
        checkPixel(pixelAt(gl, 9, 47), kRedPixel);
        checkPixel(pixelAt(gl, 20, 47), kBackgroundPixel);
    }

    TEST_CASE("GL borders: a corner radius past half the box height keeps its size while the sides have room") {
        CREACT_GL_OR_SKIP(gl);
        PrimitiveNode root = glBox(0, 0, kSize, kSize, kBackground);
        PrimitiveNode tab = glBox(2, 10, 60, 20, kRed);
        tab.paint.borderRadiusTL = tab.paint.borderRadiusTR = 16.0f;
        adopt(root, tab);
        renderFrame(gl, root);

        checkPixel(pixelAt(gl, 4, 15), kBackgroundPixel);
        checkPixel(pixelAt(gl, 59, 15), kBackgroundPixel);
        checkPixel(pixelAt(gl, 4, 28), kRedPixel);
        checkPixel(pixelAt(gl, 32, 12), kRedPixel);
    }

    TEST_CASE("GL borders: a semi-transparent border is laid over the background, not in place of it") {
        CREACT_GL_OR_SKIP(gl);
        PrimitiveNode root = glBox(0, 0, kSize, kSize, kBackground);
        PrimitiveNode card = glBox(8, 8, 48, 48, kWhite);
        card.paint.borderWidth = 6.0f;
        card.paint.borderColor = Color{0.0f, 0.0f, 0.0f, 0.5f};
        card.paint.borderRadiusTL = card.paint.borderRadiusTR = card.paint.borderRadiusBR = card.paint.borderRadiusBL =
            4.0f;
        adopt(root, card);
        renderFrame(gl, root);

        checkPixel(pixelAt(gl, 10, 32), {128, 128, 128});
        checkPixel(pixelAt(gl, 32, 32), kWhitePixel);
    }
}
