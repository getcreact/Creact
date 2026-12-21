#include "font_test_support.h"
#include "synthetic_font.h"

#include "render/backend/text/font_atlas.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <cstdint>
#include <vector>

namespace creact::test {
    namespace {
        float unitsAt32px(float units) {
            return units * 32.0f / 1000.0f;
        }

        std::vector<uint8_t> withCorruptGpos(const SyntheticFace &face) {
            std::vector<FontTable> tables = syntheticFaceTables(face);
            REQUIRE(tables.front().first == "GPOS");
            std::vector<uint8_t> &gpos = tables.front().second;
            std::fill(gpos.begin() + 10, gpos.end(), uint8_t(0xFF));

            return sfnt(tables);
        }
    }

    TEST_SUITE_BEGIN("font-atlas");

    TEST_CASE("font kerning: the kern table applies inside one face and is cached") {
        FontMemoryAssets assets;
        putDefaultFace(assets, {.family = "Kerned", .kerning = {{U'A', U'V', -80}}});
        FontAtlas atlas;
        REQUIRE(atlas.loadFonts(assets));
        void *font = atlas.findFont("", 400);
        const float first = atlas.kerning(font, 32.0f, U'A', U'V');
        CHECK(first == doctest::Approx(unitsAt32px(-80.0f)));
        CHECK(atlas.kerning(font, 32.0f, U'A', U'V') == first);
        CHECK(atlas.kerning(font, 32.0f, U'V', U'A') == 0.0f);
        CHECK(atlas.kerning(font, 32.0f, 0, U'V') == 0.0f);
    }

    TEST_CASE("font kerning: GPOS pair kerning applies through extension lookups in both pair formats") {
        for (const PairFormat format: {PairFormat::GlyphPairs, PairFormat::ClassPairs}) {
            for (const bool extension: {false, true}) {
                CAPTURE(int(format));
                CAPTURE(extension);
                FontMemoryAssets assets;
                const PairPositioning positioning{format, extension, {{U'A', U'V', -80}, {U'T', U'o', -40}}};
                putDefaultFace(assets, {.family = "Positioned", .positioning = positioning});
                FontAtlas atlas;
                REQUIRE(atlas.loadFonts(assets));
                void *font = atlas.findFont("", 400);

                CHECK(atlas.kerning(font, 32.0f, U'A', U'V') == doctest::Approx(unitsAt32px(-80.0f)));
                CHECK(atlas.kerning(font, 32.0f, U'T', U'o') == doctest::Approx(unitsAt32px(-40.0f)));
                CHECK(atlas.kerning(font, 32.0f, U'A', U'o') == 0.0f);
                CHECK(atlas.kerning(font, 32.0f, U'V', U'A') == 0.0f);
            }
        }
    }

    TEST_CASE("font kerning: pairs GPOS does not position fall back to the kern table") {
        FontMemoryAssets assets;
        const PairPositioning positioning{PairFormat::GlyphPairs, true, {{U'A', U'V', -80}}};
        putDefaultFace(
            assets, {.family = "Both", .kerning = {{U'A', U'V', -10}, {U'L', U'T', -60}}, .positioning = positioning});
        FontAtlas atlas;
        REQUIRE(atlas.loadFonts(assets));
        void *font = atlas.findFont("", 400);

        CHECK(atlas.kerning(font, 32.0f, U'A', U'V') == doctest::Approx(unitsAt32px(-80.0f)));
        CHECK(atlas.kerning(font, 32.0f, U'L', U'T') == doctest::Approx(unitsAt32px(-60.0f)));
        CHECK(atlas.kerning(font, 32.0f, U'T', U'L') == 0.0f);
    }

    TEST_CASE("font kerning: a GPOS table with corrupt offsets kerns nothing") {
        const SyntheticFace face{
            .family = "Corrupt", .positioning = PairPositioning{PairFormat::ClassPairs, true, {{U'A', U'V', -80}}}
        };
        FontMemoryAssets assets;
        assets.put(kDefaultFontAsset, withCorruptGpos(face));
        FontAtlas atlas;
        REQUIRE(atlas.loadFonts(assets));

        CHECK(atlas.kerning(atlas.findFont("", 400), 32.0f, U'A', U'V') == 0.0f);
    }

    TEST_SUITE_END();
}
