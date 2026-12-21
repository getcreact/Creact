#include "emoji_font_fixtures.h"
#include "font_test_support.h"
#include "gl_paint_fixture.h"
#include "gl_scene.h"
#include "paint_key_fixture.h"
#include "render/primitive_node.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <vector>

namespace creact::test {
    namespace {
        constexpr int kSize = kGlWindowSize;

        std::vector<int> inkedRowsAt(const HiddenGlWindow &gl, int x) {
            std::vector<int> rows;
            for (int y = 0; y < kSize; ++y) {
                if (pixelAt(gl, x, y)[0] > 128) rows.push_back(y);
            }

            return rows;
        }

        int inkMiddleAt(const HiddenGlWindow &gl, int x) {
            const std::vector<int> rows = inkedRowsAt(gl, x);
            INFO("column " << x);
            REQUIRE_FALSE(rows.empty());

            return (rows.front() + rows.back()) / 2;
        }
    }

    TEST_CASE("GL text paint: a wavy underline is drawn as one unbroken wave that rises and falls along the text") {
        CREACT_GL_OR_SKIP(gl);
        FontMemoryAssets fonts;
        putDefaultFace(fonts, {.family = "Bundled Default", .hollow = {{U' ', U'~'}}});
        PaintKeyFixture f;
        f.props(f.root, R"J({"backgroundColor":"#000000"})J");
        f.add(f.root,
              R"J({"position":"absolute","left":4,"top":4,"width":56,"height":40,"textValue":"xxx",)J"
              R"J("fontSize":24,"color":"#ffffff","textDecorationLine":"underline",)J"
              R"J("textDecorationStyle":"wavy"})J",
              PrimitiveType::Text);
        f.settle(kSize, kSize);
        renderFrame(gl, *f.root, &fonts);

        int highest = kSize;
        int lowest = 0;
        for (int x = 6; x < 30; ++x) {
            const int middle = inkMiddleAt(gl, x);
            highest = std::min(highest, middle);
            lowest = std::max(lowest, middle);
        }

        CHECK(lowest - highest >= 3);
    }

    TEST_CASE("GL text paint: a colour emoji draws in its own colours, not in the text colour") {
        CREACT_GL_OR_SKIP(gl);
        FontMemoryAssets fonts;
        fonts.put(kDefaultFontAsset, cbdtEmojiFont({grinStrike(32)}));
        PaintKeyFixture f;
        f.props(f.root, R"J({"backgroundColor":"#000000"})J");
        f.add(f.root,
              R"J({"position":"absolute","left":8,"top":8,"width":48,"height":48,"textValue":")J"
              "\xF0\x9F\x98\x80"
              R"J(","fontSize":32,"color":"#0000ff"})J",
              PrimitiveType::Text);
        f.settle(kSize, kSize);
        renderFrame(gl, *f.root, &fonts);

        checkPixel(pixelAt(gl, 8 + 16, 24), kRedPixel);
        checkPixel(pixelAt(gl, 8 + 40, 24), kBlackPixel);
    }
}
