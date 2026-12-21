#include <doctest/doctest.h>

#include "colr_fixtures.h"
#include "font_test_support.h"
#include "recording_atlas.h"

#include "render/backend/text/glyph_atlas_store.h"

#include <cstdint>

namespace creact::test {
    namespace {
        constexpr char32_t kSmiley = 0x263A;
    }

    TEST_CASE("colr atlas: a COLRv1 glyph is painted into the colour page at the requested size") {
        FontMemoryAssets assets;
        assets.put(kDefaultFontAsset, colrFont(oneGlyph(solidBox(kRed))));
        RecordingAtlas atlas;
        REQUIRE(atlas.loadFonts(assets));
        void *stack = atlas.findFont("", 400);

        CHECK_FALSE(atlas.glyph(stack, 40.0f, 400, U'A', 0).color);
        const Glyph smiley = atlas.glyph(stack, 40.0f, 400, kSmiley, 0);
        REQUIRE(smiley.valid);
        CHECK(smiley.color);
        CHECK_FALSE(smiley.layered);
        CHECK(smiley.w == 20);
        CHECK(smiley.h == 28);
        REQUIRE(atlas.colorStore().allocated());
        const uint8_t *center = centerPixelOf(atlas.colorStore(), smiley);
        CHECK(center[0] == 255);
        CHECK(center[1] == 0);
        CHECK(center[2] == 0);
        CHECK(center[3] == 255);
    }
}
