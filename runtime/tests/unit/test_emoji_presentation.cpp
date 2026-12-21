#include <doctest/doctest.h>

#include "emoji_font_fixtures.h"
#include "font_test_support.h"

#include "layout/text_layout.h"
#include "render/backend/text/emoji_presentation.h"
#include "render/backend/text/font_catalog.h"
#include "render/backend/text/font_resolver.h"
#include "render/glyph_presentation.h"

#include <span>
#include <string>
#include <vector>

namespace creact::test {
    namespace {
        constexpr char32_t kHeart = 0x2764;
        constexpr uint16_t kColorHeartGlyph = 2;
        constexpr uint16_t kColorGrinGlyph = 3;

        std::vector<uint8_t> colorFace() {
            const std::vector<FontTable> tables = syntheticFaceTables(
                {.family = "Color", .coverage = {{U'A', U'A'}}, .hollow = {{kHeart, kHeart}, {kGrinning, kGrinning}}});
            StrikeImage heart = grinStrike(32);
            heart.glyph = kColorHeartGlyph;
            StrikeImage grin = grinStrike(32);
            grin.glyph = kColorGrinGlyph;

            return withTables(tables, cbdtTables({heart, grin}));
        }

        struct TextThenColor {
            FontMemoryAssets assets;
            FontCatalog catalog;
            FontResolver resolver{catalog};
            FontStack *stack = nullptr;

            TextThenColor() {
                putDefaultFace(
                    assets, {.family = "Text", .coverage = {{U' ', U'~'}, {kHeart, kHeart}, {kGrinning, kGrinning}}});
                assets.put("fonts/Color.ttf", colorFace());
                catalog.loadAssetFonts(assets);
                stack = resolver.stack("Text, Color", 400, FontSlant::Normal);
                REQUIRE(stack != nullptr);
            }

            std::string faceOf(uint32_t cp, GlyphPresentation presentation) {
                const GlyphHit hit = resolver.glyphFor(stack, presentedCodepoint(cp, presentation));

                return hit.face ? hit.face->tables.family : std::string();
            }
        };

        class RecordingAdvances final : public MeasureGlyphSource {
        public:
            std::vector<uint32_t> cps;

            GlyphMetrics glyphMetrics(void *, float, int, uint32_t) override {
                return GlyphMetrics{true, 0, 0, 0, 0, 8.0f};
            }

            LineMetrics lineMetrics(void *, float) override { return LineMetrics{8.0f, 2.0f}; }

            void glyphAdvances(void *, float, int, std::span<const uint32_t> measured,
                               std::span<GlyphAdvance> out) override {
                cps.insert(cps.end(), measured.begin(), measured.end());
                for (GlyphAdvance &g: out) g = GlyphAdvance{true, 8.0f, 0.0f};
            }
        };

        std::vector<uint32_t> measuredCodepoints(const std::string &text) {
            RecordingAdvances glyphs;
            TextLayoutCache cache;
            layoutText(&glyphs, text, TextStyle{}, -1.0f, cache);

            return glyphs.cps;
        }
    }

    TEST_CASE("emoji presentation: emoji-default codepoints are told apart from text-default ones") {
        CHECK(defaultsToEmojiPresentation(kGrinning));
        CHECK(defaultsToEmojiPresentation(0x231A));
        CHECK(defaultsToEmojiPresentation(0x1F1E6));
        CHECK_FALSE(defaultsToEmojiPresentation(kHeart));
        CHECK_FALSE(defaultsToEmojiPresentation(U'A'));
        CHECK_FALSE(defaultsToEmojiPresentation(0x1F321));
    }

    TEST_CASE("emoji presentation: a selector after a character is measured as that character's presentation") {
        const std::vector<uint32_t> emoji = measuredCodepoints("\xE2\x9D\xA4\xEF\xB8\x8F");
        REQUIRE(emoji.size() == 1);
        CHECK(emoji[0] == presentedCodepoint(kHeart, GlyphPresentation::Emoji));

        const std::vector<uint32_t> text = measuredCodepoints("\xF0\x9F\x98\x80\xEF\xB8\x8E");
        REQUIRE(text.size() == 1);
        CHECK(text[0] == presentedCodepoint(kGrinning, GlyphPresentation::Text));

        CHECK(measuredCodepoints("A") == std::vector<uint32_t>{U'A'});
    }

    TEST_CASE("emoji presentation: the font resolver picks a colour face for emoji, listed after a text face that has the glyph") {
        TextThenColor f;

        CHECK(f.faceOf(kGrinning, GlyphPresentation::Default) == "Color");
        CHECK(f.faceOf(kHeart, GlyphPresentation::Emoji) == "Color");
    }

    TEST_CASE("emoji presentation: text presentation and text-default characters keep the first face that has them") {
        TextThenColor f;

        CHECK(f.faceOf(kHeart, GlyphPresentation::Default) == "Text");
        CHECK(f.faceOf(kGrinning, GlyphPresentation::Text) == "Text");
        CHECK(f.faceOf(U'A', GlyphPresentation::Default) == "Text");
    }
}
