#include "font_fixtures.h"
#include "render/backend/text/font_atlas.h"
#include "render/backend/text/glyph.h"
#include "render/text_metrics.h"

#include <doctest/doctest.h>

#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace creact::test {
    namespace {
        Glyph glyphOf(FontAtlas &atlas, float size, int weight, uint32_t cp) {
            return atlas.glyph(atlas.findFont("", weight), size, weight, cp, 0);
        }

        std::string extraFontName(int i) {
            return "More" + std::to_string(i) + "-Regular";
        }

        std::vector<std::vector<uint8_t>> kerningCandidates() {
            std::vector<std::vector<uint8_t>> candidates = otherFontCandidates();
            std::vector<uint8_t> wide;
            if (wideFontBytes(wide)) candidates.insert(candidates.begin(), std::move(wide));

            return candidates;
        }

        float firstLetterPairKerning(FontAtlas &atlas, void *face, float size) {
            for (uint32_t a = U'A'; a <= U'Z'; ++a) {
                for (uint32_t b = U'a'; b <= U'z'; ++b) {
                    const float kern = atlas.kerning(face, size, a, b);
                    if (kern != 0.0f) return kern;
                }
            }

            return 0.0f;
        }

        bool overflowsWithLargeCapitals(FontAtlas &atlas) {
            for (int size = 200; size <= 400; size += 4) {
                for (uint32_t cp = U'A'; cp <= U'Z'; ++cp) {
                    if (!glyphOf(atlas, float(size), 400, cp).hasInk()) return true;
                }
            }

            return false;
        }
    }

    TEST_SUITE_BEGIN("font-atlas");

    TEST_CASE("font atlas faces: a font handle survives loading more fonts") {
        std::vector<uint8_t> bytes;
        REQUIRE(wideFontBytes(bytes));
        FontMemoryAssets source;
        source.putFont("First-Regular", bytes);
        for (int i = 0; i < 8; ++i) source.putFont(extraFontName(i), bytes);

        FontAtlas atlas;
        REQUIRE(atlas.loadFont(source, FontMemoryAssets::fontPath("First-Regular"), "First-Regular"));
        void *const first = atlas.findFont("First", 400);
        REQUIRE(first != nullptr);
        for (int i = 0; i < 8; ++i) {
            REQUIRE(atlas.loadFont(source, FontMemoryAssets::fontPath(extraFontName(i)), extraFontName(i)));
        }

        CHECK(atlas.findFont("First", 400) == first);
        CHECK(glyphOf(atlas, 20.0f, 400, U'A').valid);
    }

    TEST_CASE("font atlas faces: weight 580 is not synthetic bold") {
        FontAtlas atlas;
        REQUIRE(atlas.loadFonts(""));
        const Glyph regular = glyphOf(atlas, 48.0f, 400, U'a');
        const Glyph medium = glyphOf(atlas, 48.0f, 580, U'a');

        CHECK(medium.w == regular.w);
        CHECK(medium.bearingX == regular.bearingX);
    }

    TEST_CASE("font atlas faces: small text is kerned") {
        FontMemoryAssets source;
        FontAtlas atlas;
        float kern = 0.0f;
        for (const std::vector<uint8_t> &bytes: kerningCandidates()) {
            source = FontMemoryAssets();
            source.putFont("Default-Regular", bytes);
            atlas.unloadFonts();
            REQUIRE(atlas.loadFonts(source));
            kern = firstLetterPairKerning(atlas, atlas.findFont("", 400), 11.0f);
            if (kern != 0.0f) break;
        }

        CHECK(kern != 0.0f);
    }

    TEST_CASE("font atlas faces: batched glyph advances match single glyph metrics and kerning") {
        std::vector<uint8_t> bytes;
        REQUIRE(wideFontBytes(bytes));
        FontMemoryAssets source;
        source.putFont("Default-Regular", bytes);
        FontAtlas atlas;
        REQUIRE(atlas.loadFonts(source));

        void *const face = atlas.findFont("", 400);
        const std::vector<uint32_t> cps = {U'A', U'V', U'A', U'T', U'o', U' ', U'W', U'a', 0x10FFFDu};
        std::vector<GlyphAdvance> batch(cps.size());
        atlas.glyphAdvances(face, 13.0f, 400, cps, batch);
        for (size_t i = 0; i < cps.size(); ++i) {
            const GlyphMetrics single = atlas.glyphMetrics(face, 13.0f, 400, cps[i]);
            CHECK(batch[i].valid == single.valid);
            CHECK(batch[i].advance == doctest::Approx(single.advance));
            const float kern = i > 0 ? atlas.kerning(face, 13.0f, cps[i - 1], cps[i]) : 0.0f;
            CHECK(batch[i].kerning == doctest::Approx(kern));
        }
    }

    TEST_CASE("font atlas overflow: an overflow mid-frame leaves earlier glyphs where they are") {
        FontAtlas atlas;
        REQUIRE(atlas.loadFonts(""));
        const Glyph early = glyphOf(atlas, 64.0f, 400, U'C');
        REQUIRE(early.valid);

        REQUIRE(overflowsWithLargeCapitals(atlas));

        const Glyph again = glyphOf(atlas, 64.0f, 400, U'C');
        CHECK(again.u0 == doctest::Approx(early.u0));
        CHECK(again.v0 == doctest::Approx(early.v0));
    }

    TEST_SUITE_END();
}
