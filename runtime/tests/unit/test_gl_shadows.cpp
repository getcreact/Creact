#include "gl_paint_fixture.h"
#include "gl_scene.h"
#include "render/primitive_node.h"
#include "render/style/paint_effects.h"
#include "render/style/shadow_parser.h"

#include <doctest/doctest.h>

#include <array>
#include <cstdlib>
#include <string_view>

namespace creact::test {
    namespace {
        constexpr int kSize = kGlWindowSize;

        void addBlueDropShadow(PrimitiveNode &n, float dx, float dy, float blur) {
            ShadowSpec &shadow = n.paint.editDecor().filterDropShadow;
            shadow.present = true;
            shadow.offsetX = dx;
            shadow.offsetY = dy;
            shadow.blur = blur;
            shadow.r = shadow.g = 0.0f;
            shadow.b = shadow.a = 1.0f;
        }

        void applyFilterChain(PrimitiveNode &n, std::string_view filter) {
            FilterChain chain;
            REQUIRE(parseFilterChain(filter, &chain));
            n.paint.editFilters().filter = chain.filter;
            n.paint.editDecor().filterDropShadow = chain.dropShadow;
            n.paint.editDecor().filtersDropShadow = chain.filtersShadow;
        }

        std::array<int, 3> shadowPixelUnder(const HiddenGlWindow &gl, std::string_view filter) {
            PrimitiveNode root = glBox(0, 0, kSize, kSize, kBackground);
            PrimitiveNode card = glBox(0, 0, kSize, kSize, kTransparent);
            applyFilterChain(card, filter);
            PrimitiveNode child = glBox(8, 8, 16, 16, kWhite);
            adopt(root, card);
            adopt(card, child);
            renderFrame(gl, root);

            return pixelAt(gl, 32, 32);
        }
    }

    TEST_CASE("GL shadows: an inset shadow darkens the inside edge and the centre stays clear") {
        CREACT_GL_OR_SKIP(gl);
        PrimitiveNode root = glBox(0, 0, kSize, kSize, kBackground);
        PrimitiveNode card = glBox(8, 8, 48, 48, kWhite);
        addBlackShadow(card, 0.0f, 8.0f, true);
        adopt(root, card);
        renderFrame(gl, root);

        checkPixel(pixelAt(gl, 11, 32), kBlackPixel);
        checkPixel(pixelAt(gl, 32, 32), kWhitePixel);
        checkPixel(pixelAt(gl, 4, 32), kBackgroundPixel);
    }

    TEST_CASE("GL shadows: a blurred outer shadow fades out past the box, evenly on both sides") {
        CREACT_GL_OR_SKIP(gl);
        PrimitiveNode root = glBox(0, 0, kSize, kSize, kWhite);
        PrimitiveNode card = glBox(16, 16, 32, 32, kWhite);
        addBlackShadow(card, 16.0f, 0.0f, false);
        adopt(root, card);
        renderFrame(gl, root);

        const int leftEdge = pixelAt(gl, 15, 32)[0];
        const int rightEdge = pixelAt(gl, 48, 32)[0];
        const int far = pixelAt(gl, 2, 32)[0];
        CHECK(leftEdge > 60);
        CHECK(leftEdge < 200);
        CHECK(far > leftEdge);
        CHECK(far < 255);
        CHECK(std::abs(leftEdge - rightEdge) <= 6);
        checkPixel(pixelAt(gl, 32, 32), kWhitePixel);
    }

    TEST_CASE("GL shadows: a drop shadow on a box with a child takes the child's shape, not the box's") {
        CREACT_GL_OR_SKIP(gl);
        PrimitiveNode root = glBox(0, 0, kSize, kSize, kBackground);
        PrimitiveNode card = glBox(0, 0, kSize, kSize, kTransparent);
        addBlueDropShadow(card, 16.0f, 24.0f, 0.0f);
        PrimitiveNode child = glBox(8, 8, 16, 16, kRed);
        adopt(root, card);
        adopt(card, child);
        renderFrame(gl, root);

        checkPixel(pixelAt(gl, 16, 16), kRedPixel);
        checkPixel(pixelAt(gl, 32, 40), kBluePixel);
        checkPixel(pixelAt(gl, 32, 28), kBackgroundPixel);
        checkPixel(pixelAt(gl, 56, 36), kBackgroundPixel);
    }

    TEST_CASE("GL shadows: a blurred drop shadow from a layer fades out past the child, evenly on both sides") {
        CREACT_GL_OR_SKIP(gl);
        PrimitiveNode root = glBox(0, 0, kSize, kSize, kWhite);
        PrimitiveNode card = glBox(0, 0, kSize, kSize, kTransparent);
        addBlueDropShadow(card, 0.0f, 0.0f, 8.0f);
        PrimitiveNode child = glBox(16, 16, 32, 32, kWhite);
        adopt(root, card);
        adopt(card, child);
        renderFrame(gl, root);

        const int leftEdge = pixelAt(gl, 13, 32)[0];
        const int rightEdge = pixelAt(gl, 50, 32)[0];
        CHECK(leftEdge > 40);
        CHECK(leftEdge < 220);
        CHECK(std::abs(leftEdge - rightEdge) <= 8);
        CHECK(pixelAt(gl, 1, 32)[0] > 240);
        checkPixel(pixelAt(gl, 32, 32), kWhitePixel);
    }

    TEST_CASE("GL shadows: grayscale after a drop shadow greys the shadow, grayscale before it keeps the shadow red") {
        CREACT_GL_OR_SKIP(gl);
        const std::array<int, 3> grey = shadowPixelUnder(gl, "drop-shadow(16px 16px 0 #ff0000) grayscale(1)");
        CHECK(grey[0] == grey[1]);
        CHECK(grey[1] == grey[2]);
        CHECK(grey[0] > 20);
        checkPixel(shadowPixelUnder(gl, "grayscale(1) drop-shadow(16px 16px 0 #ff0000)"), kRedPixel);
    }
}
