#include <doctest/doctest.h>

#include "emoji_font_fixtures.h"
#include "font_test_support.h"

#include "render/backend/text/bitmap_glyphs.h"
#include "render/backend/text/font_catalog.h"

#include <stb_truetype.h>

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace creact::test {
    namespace {
        constexpr uint32_t kGlyphCount = 5;

        std::optional<BitmapGlyph> cbdtGlyphAt(const std::vector<StrikeImage> &strikes, float pixelSize) {
            const std::vector<uint8_t> font = cbdtEmojiFont(strikes);

            return BitmapGlyphs::locate(font, 0).find(kGrinningGlyph, pixelSize);
        }

        std::vector<uint8_t> sbixEmojiFont(const std::vector<StrikeImage> &strikes) {
            return withTables(lettersAndHollowGrin(), {{"sbix", sbixTable(strikes, kGlyphCount)}});
        }

        std::vector<uint8_t> cutTable(std::vector<FontTable> tables, const std::string &name, size_t keep) {
            for (FontTable &table: tables) {
                if (table.first == name) table.second.resize(keep);
            }

            return withTables(lettersAndHollowGrin(), tables);
        }
    }

    TEST_CASE("bitmap glyphs: a CBDT strike gives its PNG and the small metrics that place it on the baseline") {
        const std::vector<uint8_t> font = cbdtEmojiFont({grinStrike(40)});
        const BitmapGlyphs bitmaps = BitmapGlyphs::locate(font, 0);

        CHECK_FALSE(bitmaps.empty());
        CHECK(bitmaps.has(kGrinningGlyph));
        CHECK_FALSE(bitmaps.has(1));
        const std::optional<BitmapGlyph> grin = bitmaps.find(kGrinningGlyph, 40.0f);
        REQUIRE(grin);
        CHECK(grin->ppem == 40);
        CHECK(grin->left == 0);
        CHECK(grin->width == 40);
        CHECK(grin->height == 40);
        CHECK(grin->bottom == 40 - 32);
        const std::vector<uint8_t> png = solidPng(40, 40, kEmojiRed);
        CHECK(std::vector<uint8_t>(grin->image.begin(), grin->image.end()) == png);
    }

    TEST_CASE("bitmap glyphs: the smallest strike at or above the pixel size wins, else the largest below it") {
        const std::vector<StrikeImage> strikes = {grinStrike(80), grinStrike(20), grinStrike(40)};

        CHECK(cbdtGlyphAt(strikes, 30.0f)->ppem == 40);
        CHECK(cbdtGlyphAt(strikes, 40.0f)->ppem == 40);
        CHECK(cbdtGlyphAt(strikes, 10.0f)->ppem == 20);
        CHECK(cbdtGlyphAt(strikes, 100.0f)->ppem == 80);
        CHECK_FALSE(closestStrike({}, 16.0f));
    }

    TEST_CASE("bitmap glyphs: an sbix strike gives its PNG, sized from the PNG header, placed by its origin offsets") {
        const std::vector<uint8_t> font = sbixEmojiFont({grinStrike(24), grinStrike(48)});
        const BitmapGlyphs bitmaps = BitmapGlyphs::locate(font, 0);

        CHECK(bitmaps.has(kGrinningGlyph));
        CHECK_FALSE(bitmaps.has(2));
        const std::optional<BitmapGlyph> grin = bitmaps.find(kGrinningGlyph, 30.0f);
        REQUIRE(grin);
        CHECK(grin->ppem == 48);
        CHECK(grin->width == 48);
        CHECK(grin->height == 48);
        CHECK(grin->bottom == 48 - 38);
    }

    TEST_CASE("bitmap glyphs: cut or missing bitmap tables give no bitmaps and never read past the table") {
        CHECK(BitmapGlyphs::locate(syntheticFont({}), 0).empty());
        CHECK(BitmapGlyphs::locate(cutTable(cbdtTables({grinStrike(32)}), "CBLC", 20), 0).empty());

        const std::vector<uint8_t> cutImage = cutTable(cbdtTables({grinStrike(32)}), "CBDT", 30);
        CHECK_FALSE(BitmapGlyphs::locate(cutImage, 0).has(kGrinningGlyph));

        std::vector<uint8_t> sbix = sbixTable({grinStrike(32)}, kGlyphCount);
        sbix.resize(sbix.size() - 10);
        const std::vector<uint8_t> cutSbix = withTables(lettersAndHollowGrin(), {{"sbix", sbix}});
        CHECK_FALSE(BitmapGlyphs::locate(cutSbix, 0).has(kGrinningGlyph));
    }

    TEST_CASE("font catalog: a bitmap-only font without glyf or CFF loads and maps its emoji to a colour image") {
        FontMemoryAssets assets;
        putDefaultFace(assets);
        assets.put("fonts/Emoji.ttf", bitmapOnlyEmojiFont({grinStrike(32)}));
        FontCatalog catalog;
        REQUIRE(catalog.load(assets, "fonts/Emoji.ttf", "emoji"));

        const FontFace &face = *catalog.faces().back();
        CHECK(face.tables.hasColorBitmaps);
        CHECK_FALSE(face.tables.hasOutlines);
        CHECK(stbtt_FindGlyphIndex(&face.info, int(kGrinning)) == kGrinningGlyph);
        CHECK(stbtt_IsGlyphEmpty(&face.info, kGrinningGlyph));
        CHECK(face.artOf(kGrinningGlyph) == GlyphArt::ColorImage);
        CHECK(face.artOf(1) == GlyphArt::Outline);
        int advance = 0, bearing = 0;
        stbtt_GetGlyphHMetrics(&face.info, kGrinningGlyph, &advance, &bearing);
        CHECK(advance == 600);
    }
}
