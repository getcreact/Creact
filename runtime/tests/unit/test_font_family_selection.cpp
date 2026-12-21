#include "font_fixtures.h"
#include "font_test_support.h"

#include "render/backend/text/font_atlas.h"
#include "render/backend/text/glyph.h"
#include "render/text_metrics.h"

#include <doctest/doctest.h>

#include <cstdint>
#include <string>
#include <vector>

namespace creact::test {
    namespace {
        void putBrandUiFace(FontMemoryAssets &assets, const char *stem, SyntheticFace spec) {
            spec.family = "Brand UI";
            assets.put(std::string("fonts/") + stem + ".ttf", syntheticFont(spec));
        }

        void putBrandUiFaces(FontMemoryAssets &assets) {
            putBrandUiFace(assets, "brand ui", {});
            putBrandUiFace(assets, "brand ui bold", {.style = "Bold", .weight = 700, .advance = 680});
            putBrandUiFace(assets, "brand ui semibold", {.style = "Semibold", .weight = 600, .advance = 640});
            putBrandUiFace(assets, "brand ui black", {.style = "Black", .weight = 900, .advance = 720});
            putBrandUiFace(assets, "brand ui semilight", {.style = "Semilight", .weight = 350});
            putBrandUiFace(assets, "brand ui italic", {.style = "Italic", .italic = true});
        }

        void putInterFaces(FontMemoryAssets &source, const std::vector<uint8_t> &bytes, bool italicFirst) {
            if (italicFirst) {
                source.putFont("Inter-BoldItalic", bytes);
                source.putFont("Inter-Bold", bytes);
            } else {
                source.putFont("Inter-Bold", bytes);
                source.putFont("Inter-BoldItalic", bytes);
            }
        }
    }

    TEST_SUITE_BEGIN("font-atlas");

    TEST_CASE("font family selection: faces of one family are picked by OS/2 weight and style") {
        FontMemoryAssets assets;
        putDefaultFace(assets);
        putBrandUiFaces(assets);
        FontAtlas atlas;
        REQUIRE(atlas.loadFonts(assets));
        CHECK(atlas.primaryFaceName(atlas.findFont("Brand UI", 400)) == "brand ui");
        CHECK(atlas.primaryFaceName(atlas.findFont("Brand UI", 700)) == "brand ui bold");
        CHECK(atlas.primaryFaceName(atlas.findFont("Brand UI", 600)) == "brand ui semibold");
        CHECK(atlas.primaryFaceName(atlas.findFont("Brand UI", 800)) == "brand ui black");
        CHECK(atlas.primaryFaceName(atlas.findFont("brand ui", 350)) == "brand ui semilight");
        CHECK(atlas.primaryFaceName(atlas.findFontStyled("Brand UI", 400, FontSlant::Italic)) == "brand ui italic");
        CHECK(atlas.primaryFaceName(atlas.findFontStyled("Brand UI", 400, FontSlant::Oblique)) == "brand ui italic");
        CHECK(atlas.primaryFaceName(atlas.findFont("Brand UI Bold", 400)) == "brand ui bold");

        const GlyphMetrics bold = atlas.glyphMetrics(atlas.findFont("Brand UI", 700), 20.0f, 700, U'a');
        const GlyphMetrics regular = atlas.glyphMetrics(atlas.findFont("Brand UI", 400), 20.0f, 400, U'a');
        CHECK(bold.valid);
        CHECK(bold.advance > regular.advance);
    }

    TEST_CASE("font family selection: an italic face joins its family but never outranks an upright one") {
        std::vector<uint8_t> bytes;
        REQUIRE(wideFontBytes(bytes));

        for (const bool italicFirst: {false, true}) {
            CAPTURE(italicFirst);
            FontMemoryAssets source;
            source.putFont("Default-Regular", bytes);
            putInterFaces(source, bytes, italicFirst);
            source.putFont("Slant-Italic", bytes);

            FontAtlas atlas;
            REQUIRE(atlas.loadFonts(source));

            void *fallback = atlas.findFont("", 400);
            void *upright = atlas.findFont("Inter-Bold", 700);
            void *italic = atlas.findFont("Inter-BoldItalic", 700);
            REQUIRE(fallback != nullptr);
            REQUIRE(upright != nullptr);
            REQUIRE(italic != nullptr);
            REQUIRE(upright != italic);
            REQUIRE(upright != fallback);

            const std::string uprightName = atlas.primaryFaceName(upright);
            CHECK(uprightName == "inter-bold");
            CHECK(atlas.primaryFaceName(italic) == "inter-bolditalic");
            CHECK(atlas.primaryFaceName(atlas.findFont("Inter", 700)) == uprightName);
            CHECK(atlas.primaryFaceName(atlas.findFont("Inter", 400)) == uprightName);
            CHECK(atlas.primaryFaceName(atlas.findFont("inter", 900)) == uprightName);
            CHECK(atlas.primaryFaceName(atlas.findFontStyled("Inter", 700, FontSlant::Italic)) == "inter-bolditalic");

            void *slant = atlas.findFont("Slant-Italic", 400);
            REQUIRE(slant != nullptr);
            REQUIRE(slant != fallback);
            CHECK(atlas.primaryFaceName(atlas.findFont("Slant", 400)) == atlas.primaryFaceName(slant));
        }
    }

    TEST_CASE("font family selection: italic without an italic face is a synthesized oblique") {
        FontMemoryAssets assets;
        putDefaultFace(assets, {.family = "Upright"});
        assets.put("fonts/Brand.ttf", syntheticFont({.family = "Brand"}));
        assets.put("fonts/Brand-Italic.ttf", syntheticFont({.family = "Brand", .style = "Italic", .italic = true}));
        FontAtlas atlas;
        REQUIRE(atlas.loadFonts(assets));
        void *upright = atlas.findFont("Upright", 400);
        void *italic = atlas.findFontStyled("Upright", 400, FontSlant::Italic);
        REQUIRE(upright != nullptr);
        REQUIRE(italic != nullptr);
        CHECK(atlas.primaryFaceName(italic) == "default");
        CHECK(atlas.synthesizesOblique(italic, U'H'));
        CHECK_FALSE(atlas.synthesizesOblique(upright, U'H'));

        const Glyph u = atlas.glyph(upright, 32.0f, 400, U'H', 0);
        const Glyph s = atlas.glyph(italic, 32.0f, 400, U'H', 0);
        REQUIRE(u.hasInk());
        REQUIRE(s.hasInk());
        CHECK(s.advance == doctest::Approx(u.advance));
        CHECK(s.h == u.h);
        CHECK(s.bearingY == u.bearingY);
        CHECK(s.w > u.w);
        CHECK(s.w <= u.w + int(0.25f * float(u.h)) + 2);
        CHECK((s.u0 != u.u0 || s.v0 != u.v0));

        const GlyphMetrics measured = atlas.glyphMetrics(italic, 32.0f, 400, U'H');
        CHECK(measured.advance == doctest::Approx(s.advance));
        CHECK(measured.w == s.w);
        CHECK(measured.bearingX == s.bearingX);

        void *real = atlas.findFontStyled("Brand", 400, FontSlant::Italic);
        CHECK(atlas.primaryFaceName(real) == "brand-italic");
        CHECK_FALSE(atlas.synthesizesOblique(real, U'H'));
    }

    TEST_CASE("font family selection: a bundled bold file beats synthetic bold") {
        FontMemoryAssets assets;
        putDefaultFace(assets);
        assets.put("fonts/Brand.ttf", syntheticFont({.family = "Inner"}));
        assets.put("fonts/Brand-Bold.ttf", syntheticFont({.family = "Inner", .style = "Bold", .weight = 700}));
        FontAtlas atlas;
        REQUIRE(atlas.loadFonts(assets));

        CHECK(atlas.primaryFaceName(atlas.findFont("Brand", 400)) == "brand");
        CHECK(atlas.primaryFaceName(atlas.findFont("Brand", 700)) == "brand-bold");
        CHECK(atlas.primaryFaceName(atlas.findFont("Brand-Bold", 400)) == "brand-bold");
    }

    TEST_CASE("font family selection: synthetic bold only when the chosen face is not bold itself") {
        FontMemoryAssets assets;
        putDefaultFace(assets);
        assets.put("fonts/Brand-Bold.ttf", syntheticFont({.family = "Bold Face", .style = "Bold", .weight = 700}));
        assets.put("fonts/Plain.ttf", syntheticFont({.family = "Plain Face"}));
        FontAtlas atlas;
        REQUIRE(atlas.loadFonts(assets));

        void *brandBold = atlas.findFont("Brand", 700);
        REQUIRE(atlas.primaryFaceName(brandBold) == "brand-bold");
        const GlyphMetrics realBold = atlas.glyphMetrics(brandBold, 20.0f, 700, U'a');
        const GlyphMetrics asRegular = atlas.glyphMetrics(brandBold, 20.0f, 400, U'a');
        CHECK(realBold.w == asRegular.w);
        CHECK(realBold.advance == asRegular.advance);

        void *plain = atlas.findFont("Plain", 700);
        REQUIRE(atlas.primaryFaceName(plain) == "plain");
        CHECK(atlas.glyphMetrics(plain, 20.0f, 700, U'a').w > atlas.glyphMetrics(plain, 20.0f, 400, U'a').w);
    }

    TEST_CASE("font family selection: a font file with a non-ASCII name loads by its stem") {
        FontMemoryAssets assets;
        putDefaultFace(assets);
        assets.put("fonts/\xe4\xb8\xad.ttf", syntheticFont({.family = "Inner"}));
        FontAtlas atlas;
        REQUIRE(atlas.loadFonts(assets));
        CHECK(atlas.primaryFaceName(atlas.findFont("\xe4\xb8\xad", 400)) == "\xe4\xb8\xad");
    }

    TEST_SUITE_END();
}
