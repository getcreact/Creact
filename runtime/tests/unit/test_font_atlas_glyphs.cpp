#include "font_fixtures.h"
#include "recording_atlas.h"

#include "render/backend/text/font_atlas.h"
#include "render/backend/text/glyph.h"
#include "render/text_metrics.h"

#include <doctest/doctest.h>

#include <cstdint>
#include <string_view>

namespace creact::test {
    TEST_SUITE_BEGIN("font-atlas");

    TEST_CASE("font atlas glyphs: uvs stay inside the atlas") {
        RecordingAtlas atlas;
        REQUIRE(withFonts(atlas));

        for (uint32_t cp = U'A'; cp <= U'Z'; ++cp) {
            const Glyph g = glyphOf(atlas, "", 18.0f, 400, cp);
            REQUIRE(g.valid);
            CHECK(g.u0 >= 0.0f);
            CHECK(g.v0 >= 0.0f);
            CHECK(g.u1 <= 1.0f);
            CHECK(g.v1 <= 1.0f);
            CHECK(g.u1 > g.u0);
            CHECK(g.v1 > g.v0);
        }
    }

    TEST_CASE("font atlas glyphs: the same glyph is cached, not repacked") {
        RecordingAtlas atlas;
        REQUIRE(withFonts(atlas));

        const Glyph first = glyphOf(atlas, "", 32.0f, 400, U'W');
        const Glyph second = glyphOf(atlas, "", 32.0f, 400, U'W');
        REQUIRE(first.valid);
        REQUIRE(second.valid);
        CHECK(first.u0 == doctest::Approx(second.u0));
        CHECK(first.v0 == doctest::Approx(second.v0));
        CHECK(first.u1 == doctest::Approx(second.u1));
        CHECK(first.v1 == doctest::Approx(second.v1));
    }

    TEST_CASE("font atlas glyphs: a whitespace glyph is valid but has no bitmap") {
        RecordingAtlas atlas;
        REQUIRE(withFonts(atlas));

        const Glyph g = glyphOf(atlas, "", 20.0f, 400, U' ');
        CHECK(g.valid);
        CHECK(g.w == 0);
        CHECK(g.h == 0);
        CHECK(g.advance > 0.0f);
    }

    TEST_CASE("font atlas glyphs: line metrics are positive for a loaded font") {
        RecordingAtlas atlas;
        REQUIRE(withFonts(atlas));

        const LineMetrics m = atlas.lineMetrics(atlas.findFont("", 400), 20.0f);
        CHECK(m.ascent > 0.0f);
        CHECK(m.descent >= 0.0f);
    }

    TEST_CASE("font atlas glyphs: an unknown family falls back to the default font") {
        RecordingAtlas atlas;
        REQUIRE(withFonts(atlas));

        void *fallback = atlas.findFont("no-such-family-xyz", 400);
        REQUIRE(fallback != nullptr);
        CHECK(atlas.primaryFaceName(fallback) == atlas.primaryFaceName(atlas.findFont("", 400)));

        const Glyph viaUnknown = glyphOf(atlas, "no-such-family-xyz", 24.0f, 400, U'M');
        const Glyph viaDefault = glyphOf(atlas, "", 24.0f, 400, U'M');
        REQUIRE(viaUnknown.valid);
        CHECK(viaUnknown.advance == doctest::Approx(viaDefault.advance));
        CHECK(viaUnknown.u0 == doctest::Approx(viaDefault.u0));
        CHECK(viaUnknown.v0 == doctest::Approx(viaDefault.v0));
    }

    TEST_CASE("font atlas glyphs: subpixel phases share the advance and only move the bitmap") {
        RecordingAtlas atlas;
        REQUIRE(withFonts(atlas));

        void *handle = atlas.findFont("", 400);
        REQUIRE(handle != nullptr);

        const Glyph base = atlas.glyph(handle, 17.0f, 400, U'n', 0);
        REQUIRE(base.valid);
        REQUIRE(base.w > 0);
        for (int phase = 1; phase < kSubpixelPhases; ++phase) {
            const Glyph g = atlas.glyph(handle, 17.0f, 400, U'n', phase);
            REQUIRE(g.valid);
            CHECK(g.advance == doctest::Approx(base.advance));
            CHECK(g.bearingX >= base.bearingX);
            CHECK(g.bearingX <= base.bearingX + 1);
            CHECK(g.w >= base.w - 1);
            CHECK(g.w <= base.w + 1);
            CHECK(g.bearingY == base.bearingY);
            CHECK(g.h == base.h);
            CHECK((g.u0 != base.u0 || g.v0 != base.v0));
        }

        const Glyph wrapped = atlas.glyph(handle, 17.0f, 400, U'n', kSubpixelPhases);
        CHECK(wrapped.u0 == doctest::Approx(base.u0));
        CHECK(wrapped.v0 == doctest::Approx(base.v0));
    }

    TEST_CASE("font atlas glyphs: synthetic bold widens the ink but not the advance") {
        RecordingAtlas atlas;
        REQUIRE(withFonts(atlas));

        const Glyph regular = glyphOf(atlas, "", 16.0f, 400, U'a');
        const Glyph bold = glyphOf(atlas, "", 16.0f, 700, U'a');
        REQUIRE(regular.valid);
        REQUIRE(bold.valid);
        CHECK(bold.advance == doctest::Approx(regular.advance));
        CHECK(bold.bearingX <= regular.bearingX);
        CHECK(bold.bearingX >= regular.bearingX - 1);
        CHECK(bold.w >= regular.w);
        CHECK(bold.w <= regular.w + 2);
        CHECK(bold.h >= regular.h);
        CHECK(bold.h <= regular.h + 2);
        CHECK((bold.u0 != regular.u0 || bold.v0 != regular.v0));

        const Glyph semi = glyphOf(atlas, "", 16.0f, 500, U'a');
        CHECK(semi.u0 == doctest::Approx(regular.u0));
        CHECK(semi.v0 == doctest::Approx(regular.v0));
    }

    TEST_CASE("font atlas glyphs: the measure path and the draw path agree on advances") {
        RecordingAtlas atlas;
        REQUIRE(withFonts(atlas));

        void *handle = atlas.findFont("", 700);
        REQUIRE(handle != nullptr);

        for (const char32_t cp: std::u32string_view(U"Anything urgent")) {
            const GlyphMetrics m = atlas.glyphMetrics(handle, 15.0f, 700, cp);
            for (int phase = 0; phase < kSubpixelPhases; ++phase) {
                const Glyph d = atlas.glyph(handle, 15.0f, 700, cp, phase);
                CHECK(d.valid == m.valid);
                CHECK(d.advance == doctest::Approx(m.advance));
            }
        }
    }

    TEST_CASE("font atlas glyphs: glyph metrics match the drawn glyph's box") {
        RecordingAtlas atlas;
        REQUIRE(withFonts(atlas));

        const Glyph g = glyphOf(atlas, "", 22.0f, 400, U'g');
        const GlyphMetrics m = atlas.glyphMetrics(atlas.findFont("", 400), 22.0f, 400, U'g');
        CHECK(m.valid == g.valid);
        CHECK(m.w == g.w);
        CHECK(m.h == g.h);
        CHECK(m.bearingX == g.bearingX);
        CHECK(m.bearingY == g.bearingY);
        CHECK(m.advance == doctest::Approx(g.advance));
    }

    TEST_CASE("font atlas glyphs: a font-family stack resolves left to right") {
        FontMemoryAssets source;
        REQUIRE(loadThreeNamedFonts(source));

        FontAtlas atlas;
        REQUIRE(atlas.loadFonts(source));

        void *fallback = atlas.findFont("", 400);
        void *alpha = atlas.findFont("Alpha", 400);
        void *beta = atlas.findFont("Beta", 400);
        REQUIRE(fallback != nullptr);
        REQUIRE(alpha != nullptr);
        REQUIRE(beta != nullptr);
        REQUIRE(alpha != beta);
        REQUIRE(alpha != fallback);
        REQUIRE(beta != fallback);

        const auto primary = [&atlas](const char *family) {
            return atlas.primaryFaceName(atlas.findFont(family, 400));
        };
        CHECK(primary("Alpha") == "alpha-regular");
        CHECK(primary("Beta") == "beta-regular");
        CHECK(primary("") == "default");
        CHECK(primary("Alpha, Beta, sans-serif") == "alpha-regular");
        CHECK(primary("NoSuchFont, Beta, sans-serif") == "beta-regular");
        CHECK(primary("\"Alpha Missing\", 'Beta', sans-serif") == "beta-regular");
        CHECK(primary("NoSuchFont, AlsoMissing") == "default");
        CHECK(primary("alpha, beta") == "alpha-regular");
        CHECK(primary("  Alpha-Regular  , Beta") == "alpha-regular");
        CHECK(atlas.findFont("Alpha, Beta", 400) == atlas.findFont("Alpha, Beta", 400));
    }

    TEST_SUITE_END();
}
