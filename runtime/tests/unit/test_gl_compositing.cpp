#include "gl_scene.h"

#include "render/primitive_node.h"
#include "render/style/color.h"
#include "render/style/transform_parser.h"

#include <doctest/doctest.h>

#include <array>
#include <optional>

namespace creact::test {
    namespace {
        constexpr int kSize = kGlWindowSize;
        constexpr Color kBackground{10 / 255.0f, 20 / 255.0f, 30 / 255.0f, 1.0f};
        constexpr Color kRed{1.0f, 0.0f, 0.0f, 1.0f};
        constexpr Color kGreen{0.0f, 200 / 255.0f, 0.0f, 1.0f};

        constexpr std::array<int, 3> kBackgroundPixel{10, 20, 30};
        constexpr std::array<int, 3> kGreenPixel{0, 200, 0};
        constexpr std::array<int, 3> kHalfGreenPixel{5, 110, 15};
        constexpr std::array<int, 3> kQuarterGreenPixel{8, 65, 23};

        PrimitiveNode fadedGroup(float x, float y, float w, float h) {
            PrimitiveNode group = glBox(x, y, w, h, kTransparent);
            group.paint.opacity = 0.5f;

            return group;
        }

        PrimitiveNode roundedClip(float x, float y, float size) {
            PrimitiveNode clip = glBox(x, y, size, size, kTransparent);
            clip.overflow = OverflowMode::Hidden;
            clip.paint.borderRadiusTL = clip.paint.borderRadiusTR = clip.paint.borderRadiusBR =
                clip.paint.borderRadiusBL = size / 2.0f;

            return clip;
        }

        PrimitiveNode rotatedSquareClip() {
            PrimitiveNode diamond = glBox(16, 16, 32, 32, kTransparent);
            diamond.overflow = OverflowMode::Hidden;
            const std::optional<TransformMatrix2x3> parsedTransform = parseTransform("rotate(45deg)");
            REQUIRE(parsedTransform);
            diamond.paint.transform = *parsedTransform;

            return diamond;
        }
    }

    TEST_CASE("GL compositing: a faded group with overlapping children blends once, as one layer") {
        CREACT_GL_OR_SKIP(gl);
        PrimitiveNode root = glBox(0, 0, kSize, kSize, kBackground);
        PrimitiveNode group = fadedGroup(0, 0, kSize, kSize);
        PrimitiveNode under = glBox(0, 0, kSize, kSize, kRed);
        PrimitiveNode over = glBox(0, 0, kSize, kSize, kGreen);
        adopt(root, group);
        adopt(group, under);
        adopt(group, over);
        renderFrame(gl, root);

        checkPixel(pixelAt(gl, 32, 32), kHalfGreenPixel);
    }

    TEST_CASE("GL compositing: a faded group inside a faded group blends into the outer layer, not the screen") {
        CREACT_GL_OR_SKIP(gl);
        PrimitiveNode root = glBox(0, 0, kSize, kSize, kBackground);
        PrimitiveNode outer = fadedGroup(0, 0, kSize, kSize);
        PrimitiveNode inner = fadedGroup(0, 0, kSize, kSize);
        PrimitiveNode under = glBox(0, 0, kSize, kSize, kRed);
        PrimitiveNode over = glBox(0, 0, kSize, kSize, kGreen);
        adopt(root, outer);
        adopt(outer, inner);
        adopt(inner, under);
        adopt(inner, over);
        renderFrame(gl, root);

        checkPixel(pixelAt(gl, 32, 32), kQuarterGreenPixel);
    }

    TEST_CASE("GL compositing: a translated parent carries its child") {
        CREACT_GL_OR_SKIP(gl);
        PrimitiveNode root = glBox(0, 0, kSize, kSize, kBackground);
        PrimitiveNode parent = glBox(0, 0, 16, 16, kTransparent);
        const std::optional<TransformMatrix2x3> parsedTransform = parseTransform("translate(40px, 40px)");
        REQUIRE(parsedTransform);
        parent.paint.transform = *parsedTransform;
        PrimitiveNode child = glBox(0, 0, 16, 16, kGreen);
        adopt(root, parent);
        adopt(parent, child);
        renderFrame(gl, root);

        checkPixel(pixelAt(gl, 48, 48), kGreenPixel);
        checkPixel(pixelAt(gl, 58, 48), kBackgroundPixel);
        checkPixel(pixelAt(gl, 48, 58), kBackgroundPixel);
        checkPixel(pixelAt(gl, 8, 8), kBackgroundPixel);
    }

    TEST_CASE("GL compositing: a faded group under a translated parent is drawn at the translated place") {
        CREACT_GL_OR_SKIP(gl);
        PrimitiveNode root = glBox(0, 0, kSize, kSize, kBackground);
        PrimitiveNode parent = glBox(0, 0, 16, 16, kTransparent);
        const std::optional<TransformMatrix2x3> parsedTransform = parseTransform("translate(40px, 40px)");
        REQUIRE(parsedTransform);
        parent.paint.transform = *parsedTransform;
        PrimitiveNode group = fadedGroup(0, 0, 16, 16);
        PrimitiveNode under = glBox(0, 0, 16, 16, kRed);
        PrimitiveNode over = glBox(0, 0, 16, 16, kGreen);
        adopt(root, parent);
        adopt(parent, group);
        adopt(group, under);
        adopt(group, over);
        renderFrame(gl, root);

        checkPixel(pixelAt(gl, 48, 48), kHalfGreenPixel);
        checkPixel(pixelAt(gl, 58, 48), kBackgroundPixel);
        checkPixel(pixelAt(gl, 8, 8), kBackgroundPixel);
    }

    TEST_CASE("GL compositing: overflow hidden with a radius clips children to the rounded shape") {
        CREACT_GL_OR_SKIP(gl);
        PrimitiveNode root = glBox(0, 0, kSize, kSize, kBackground);
        PrimitiveNode circle = roundedClip(0, 0, kSize);
        PrimitiveNode fill = glBox(0, 0, kSize, kSize, kGreen);
        adopt(root, circle);
        adopt(circle, fill);
        renderFrame(gl, root);

        checkPixel(pixelAt(gl, 32, 32), kGreenPixel);
        checkPixel(pixelAt(gl, 2, 2), kBackgroundPixel);
        checkPixel(pixelAt(gl, kSize - 3, kSize - 3), kBackgroundPixel);
        checkPixel(pixelAt(gl, 32, 2), kGreenPixel);
    }

    TEST_CASE("GL compositing: a child translated half out of a rounded clip still ends at the rounded edge") {
        CREACT_GL_OR_SKIP(gl);
        PrimitiveNode root = glBox(0, 0, kSize, kSize, kBackground);
        PrimitiveNode circle = roundedClip(0, 0, kSize);
        PrimitiveNode fill = glBox(0, 0, kSize, kSize, kGreen);
        const std::optional<TransformMatrix2x3> parsedTransform = parseTransform("translate(32px, 0px)");
        REQUIRE(parsedTransform);
        fill.paint.transform = *parsedTransform;
        adopt(root, circle);
        adopt(circle, fill);
        renderFrame(gl, root);

        checkPixel(pixelAt(gl, 48, 32), kGreenPixel);
        checkPixel(pixelAt(gl, 16, 32), kBackgroundPixel);
        checkPixel(pixelAt(gl, 60, 4), kBackgroundPixel);
    }

    TEST_CASE("GL compositing: a clip under rotation clips to the rotated square") {
        CREACT_GL_OR_SKIP(gl);
        PrimitiveNode root = glBox(0, 0, kSize, kSize, kBackground);
        PrimitiveNode diamond = rotatedSquareClip();
        PrimitiveNode fill = glBox(0, 0, kSize, kSize, kGreen);
        adopt(root, diamond);
        adopt(diamond, fill);
        renderFrame(gl, root);

        checkPixel(pixelAt(gl, 32, 32), kGreenPixel);
        checkPixel(pixelAt(gl, 32, 12), kGreenPixel);
        checkPixel(pixelAt(gl, 18, 18), kBackgroundPixel);
    }

    TEST_CASE("GL compositing: a rounded clip inside a rotated clip shows only where both clips overlap") {
        CREACT_GL_OR_SKIP(gl);
        PrimitiveNode root = glBox(0, 0, kSize, kSize, kBackground);
        PrimitiveNode diamond = rotatedSquareClip();
        PrimitiveNode circle = roundedClip(20, 4, 24);
        PrimitiveNode fill = glBox(0, 0, kSize, kSize, kGreen);
        adopt(root, diamond);
        adopt(diamond, circle);
        adopt(circle, fill);
        renderFrame(gl, root);

        const std::array<int, 3> insideBoth = pixelAt(gl, 39, 25);
        const std::array<int, 3> insideCircleOnly = pixelAt(gl, 48, 16);
        const std::array<int, 3> insideDiamondOnly = pixelAt(gl, 32, 32);
        checkPixel(insideBoth, kGreenPixel);
        checkPixel(insideCircleOnly, kBackgroundPixel);
        checkPixel(insideDiamondOnly, kBackgroundPixel);
    }
}
