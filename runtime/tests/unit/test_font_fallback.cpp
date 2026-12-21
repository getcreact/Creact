#include "font_fixtures.h"
#include "font_test_support.h"

#include "render/backend/text/font_atlas.h"
#include "render/backend/text/font_manifest.h"
#include "render/backend/text/glyph.h"
#include "render/text_metrics.h"

#include <doctest/doctest.h>
#include <stb_truetype.h>

#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace creact::test {
    namespace {
        constexpr char32_t kOnlyInSecond = 0x2654;
        constexpr char32_t kOnlyInDefault = 0x0283;
        constexpr char32_t kInNoBundledFace = 0x00E9;
        constexpr char32_t kSmiley = 0x263A;

        struct NarrowFont {
            std::vector<uint8_t> bytes;
            uint32_t missingCodepoint = 0;
        };

        bool hasInkedGlyph(const stbtt_fontinfo &font, uint32_t cp) {
            int x0 = 0, y0 = 0, x1 = 0, y1 = 0;
            if (!stbtt_GetCodepointBox(&font, int(cp), &x0, &y0, &x1, &y1)) return false;

            return x1 > x0 && y1 > y0;
        }

        uint32_t codepointOnlyIn(const std::vector<uint8_t> &have, const std::vector<uint8_t> &lack) {
            stbtt_fontinfo a{};
            stbtt_fontinfo b{};
            if (!stbtt_InitFont(&a, have.data(), 0)) return 0;

            if (!stbtt_InitFont(&b, lack.data(), 0)) return 0;

            for (uint32_t cp = 0x21; cp < 0x2600; ++cp) {
                if (stbtt_FindGlyphIndex(&a, int(cp)) == 0) continue;

                if (stbtt_FindGlyphIndex(&b, int(cp)) != 0) continue;

                if (hasInkedGlyph(a, cp)) return cp;
            }

            return 0;
        }

        std::optional<NarrowFont> fontLackingAGlyphOf(const std::vector<uint8_t> &wide) {
            for (std::vector<uint8_t> &candidate: otherFontCandidates()) {
                const uint32_t cp = codepointOnlyIn(wide, candidate);
                if (cp != 0) return NarrowFont{std::move(candidate), cp};
            }

            return std::nullopt;
        }

        Glyph glyphIn(FontAtlas &atlas, const char *family, uint32_t cp) {
            return atlas.glyph(atlas.findFont(family, 400), 24.0f, 400, cp, 0);
        }

        SyntheticFace hollowFace() {
            return {.family = "Hollow Face", .coverage = {{U'A', U'A'}}, .hollow = {{U' ', U' '}, {kSmiley, kSmiley}}};
        }
    }

    TEST_SUITE_BEGIN("font-atlas");

    TEST_CASE("font fallback: a codepoint the chosen face lacks is rasterised from another font") {
        std::vector<uint8_t> wide;
        REQUIRE(wideFontBytes(wide));

        const std::optional<NarrowFont> narrow = fontLackingAGlyphOf(wide);
        REQUIRE_MESSAGE(narrow, "no installed font lacks a glyph the wide font has");
        const uint32_t cp = narrow->missingCodepoint;

        FontMemoryAssets source;
        source.putFont("Default-Regular", wide);
        source.putFont("Narrow-Regular", narrow->bytes);

        FontAtlas atlas;
        REQUIRE(atlas.loadFonts(source));

        void *narrowFace = atlas.findFont("Narrow", 400);
        void *wideFace = atlas.findFont("", 400);
        REQUIRE(narrowFace != nullptr);
        REQUIRE(wideFace != nullptr);
        REQUIRE(narrowFace != wideFace);

        const Glyph fromWide = glyphIn(atlas, "", cp);
        const Glyph fromNarrow = glyphIn(atlas, "Narrow", cp);
        REQUIRE(fromWide.valid);
        REQUIRE(fromWide.hasInk());

        CHECK(fromNarrow.valid);
        CHECK(fromNarrow.w == fromWide.w);
        CHECK(fromNarrow.h == fromWide.h);
        CHECK(fromNarrow.bearingX == fromWide.bearingX);
        CHECK(fromNarrow.bearingY == fromWide.bearingY);
        CHECK(fromNarrow.advance == doctest::Approx(fromWide.advance));
    }

    TEST_CASE("font fallback: an empty outline gives way to a later face that draws the codepoint") {
        FontMemoryAssets assets;
        putDefaultFace(assets);
        assets.put("fonts/Hollow.ttf", syntheticFont(hollowFace()));
        assets.put("fonts/Inked.ttf", syntheticFont({.family = "Inked Face", .coverage = {{kSmiley, kSmiley}}}));

        FontAtlas atlas;
        REQUIRE(atlas.loadFonts(assets));
        void *stack = atlas.findFont("Hollow, Inked", 400);
        REQUIRE(atlas.primaryFaceName(stack) == "hollow");

        CHECK(atlas.glyphFaceName(stack, kSmiley) == "inked");
        CHECK(atlas.glyphFaceName(stack, 'A') == "hollow");
        CHECK(atlas.glyphFaceName(stack, ' ') == "hollow");
        CHECK(atlas.glyph(stack, 16.0f, 400, kSmiley, 0).hasInk());
    }

    TEST_CASE("font fallback: a missing codepoint falls back family by family, then default, then the OS chain") {
        FontMemoryAssets assets;
        putDefaultFace(assets, {.coverage = {{U' ', U'~'}, {kOnlyInDefault, kOnlyInDefault}}});
        assets.put("fonts/Primary.ttf", syntheticFont({.family = "Primary Face"}));
        const SyntheticFace second{.family = "Second Face", .coverage = {{kOnlyInSecond, kOnlyInSecond}}};
        assets.put("fonts/Second.ttf", syntheticFont(second));

        FontAtlas atlas;
        REQUIRE(atlas.loadFonts(assets));
        void *stack = atlas.findFont("Primary, Second", 400);
        REQUIRE(atlas.primaryFaceName(stack) == "primary");

        CHECK(atlas.glyphFaceName(stack, U'A') == "primary");
        CHECK(atlas.glyphFaceName(stack, kOnlyInSecond) == "second");
        CHECK(atlas.glyphFaceName(atlas.findFont("Primary", 400), kOnlyInDefault) == "default");

        const std::string fromSystem = atlas.glyphFaceName(stack, kInNoBundledFace);
        CHECK_FALSE(fromSystem.empty());
        CHECK(fromSystem != "primary");
        CHECK(fromSystem != "second");
        CHECK(fromSystem != "default");

        const GlyphMetrics measured = atlas.glyphMetrics(stack, 18.0f, 400, kOnlyInSecond);
        const Glyph painted = atlas.glyph(stack, 18.0f, 400, kOnlyInSecond, 0);
        CHECK(measured.valid);
        CHECK(measured.advance == doctest::Approx(painted.advance));
        CHECK(measured.w == painted.w);
        CHECK(measured.h == painted.h);

        CHECK(atlas.kerning(stack, 18.0f, U'A', kOnlyInSecond) == doctest::Approx(0.0f));
    }

    TEST_CASE("font fallback: a codepoint no font has is the primary face's notdef, measured as painted") {
        FontMemoryAssets assets;
        putDefaultFace(assets);
        FontAtlas atlas;
        REQUIRE(atlas.loadFonts(assets));

        void *stack = atlas.findFont("", 400);
        const uint32_t cp = 0x10FFFDu;
        CHECK(atlas.glyphFaceName(stack, cp) == "default");

        const GlyphMetrics m = atlas.glyphMetrics(stack, 20.0f, 400, cp);
        const Glyph g = atlas.glyph(stack, 20.0f, 400, cp, 0);
        CHECK(m.valid);
        CHECK(g.valid);
        CHECK(m.advance > 0.0f);
        CHECK(m.advance == doctest::Approx(g.advance));
        CHECK(m.w == g.w);
        CHECK(m.h == g.h);
    }

    TEST_CASE("font fallback: a unicode-range rule that skips the space is not the primary face") {
        FontMemoryAssets assets;
        putDefaultFace(assets);
        assets.put("static/Digits.ttf", syntheticFont({.family = "Digits Face"}));
        assets.put("static/Text.ttf", syntheticFont({.family = "Text Face"}));
        assets.putText(kFontManifestAsset, R"({"faces":[
        {"family":"Mixed","src":["/static/Text.ttf"]},
        {"family":"Mixed","src":["/static/Digits.ttf"],"unicodeRange":[[48,57]]}
    ]})");
        FontAtlas atlas;
        REQUIRE(atlas.loadFonts(assets));
        void *mixed = atlas.findFont("Mixed", 400);
        CHECK(atlas.glyphFaceName(mixed, U'7') == "digits");
        CHECK(atlas.primaryFaceName(mixed) == "text");
    }

    TEST_SUITE_END();
}
