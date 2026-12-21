#include "gl_scene.h"
#include "render/backend/gl/programs.h"
#include "render/generated_images.h"
#include "render/primitive_node.h"

#include <doctest/doctest.h>

#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace creact::test {
    namespace {
        constexpr int kSize = kGlWindowSize;
        constexpr int kTolerance = 2;

        constexpr Color kBackground{10 / 255.0f, 17 / 255.0f, 31 / 255.0f, 1.0f};
        constexpr Color kGreen{35 / 255.0f, 198 / 255.0f, 97 / 255.0f, 1.0f};
        constexpr Color kTransparent{0, 0, 0, 0};

        PrimitiveNode column(float x, float w, Color background, float opacity) {
            PrimitiveNode n = glBox(x, 0, w, kSize, background);
            n.paint.opacity = opacity;

            return n;
        }

        PrimitiveNode imageColumn(float x, const std::string &asset, BlendMode blendMode) {
            PrimitiveNode n = column(x, kSize / 2, kTransparent, 1.0f);
            n.type = PrimitiveType::Image;
            n.editMedia().imageAsset = asset;
            n.paint.blendMode = blendMode;

            return n;
        }

        std::string publishSolidImage(const uint8_t (&rgba)[4]) {
            uint32_t packed = 0;
            std::memcpy(&packed, rgba, sizeof(packed));
            const std::string asset = newGeneratedImageName("test");
            publishGeneratedImage(asset, 2, 2, std::vector<uint32_t>(4, packed));

            return asset;
        }
    }

    TEST_CASE("GL programs: the embedded shaders compile and link on a real GL 3.3 core context") {
        CREACT_GL_OR_SKIP(gl);

        GLPrograms programs;
        CHECK(programs.build());
        CHECK(programs.box.viewport >= 0);
        CHECK(programs.text.texture >= 0);
        CHECK(programs.image.texture >= 0);
        programs.release();
    }

    TEST_CASE("GL opacity and blending: opacity blends once, and nested opacity multiplies") {
        CREACT_GL_OR_SKIP(gl);

        PrimitiveNode root = column(0, kSize, kBackground, 1.0f);
        PrimitiveNode faded = column(0, kSize / 2, kGreen, 0.35f);
        PrimitiveNode outer = column(kSize / 2, kSize / 2, kTransparent, 0.5f);
        PrimitiveNode inner = column(kSize / 2, kSize / 2, Color{1, 1, 1, 1}, 0.5f);
        adopt(root, faded);
        adopt(root, outer);
        adopt(outer, inner);
        renderFrame(gl, root);

        checkPixel(pixelAt(gl, 8, 8), {19, 80, 54}, kTolerance);
        checkPixel(pixelAt(gl, kSize - 8, 8), {71, 77, 87}, kTolerance);
    }

    TEST_CASE("GL opacity and blending: screen blending brightens the backdrop instead of covering it") {
        CREACT_GL_OR_SKIP(gl);

        const uint8_t texel[4] = {100, 50, 200, 255};
        const std::string asset = publishSolidImage(texel);
        PrimitiveNode root = column(0, kSize, kBackground, 1.0f);
        PrimitiveNode screened = imageColumn(0, asset, BlendMode::Screen);
        PrimitiveNode covering = imageColumn(kSize / 2, asset, BlendMode::Normal);
        adopt(root, screened);
        adopt(root, covering);
        renderFrame(gl, root);
        releaseGeneratedImage(asset);

        checkPixel(pixelAt(gl, 8, 8), {106, 64, 207}, kTolerance);
        checkPixel(pixelAt(gl, kSize - 8, 8), {100, 50, 200}, kTolerance);
    }
}
