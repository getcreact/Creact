#include "engine_test_support.h"
#include "font_test_support.h"

#include "render/backend/text/font_atlas.h"
#include "render/backend/text/font_manifest.h"

#include <doctest/doctest.h>

namespace creact::test {
    TEST_SUITE_BEGIN("font-atlas");

    TEST_CASE("font manifest loading: @font-face families load, shadow installed fonts and split by unicode-range") {
        FontMemoryAssets assets;
        putDefaultFace(assets);
        assets.put("fonts/Brand-Regular.ttf", syntheticFont({.family = "Regular Face"}));
        assets.put("fonts/BrandBold.ttf", syntheticFont({.family = "Bold Face"}));
        assets.put("fonts/Slanted.ttf", syntheticFont({.family = "Slanted", .style = "Italic", .italic = true}));
        assets.put("static/Letters.ttf", syntheticFont({.family = "Letters Face"}));
        assets.put("static/Digits.ttf", syntheticFont({.family = "Digits Face"}));
        assets.putText(kFontManifestAsset, R"({"faces":[
        {"family":"Brand","weight":[400,400],"style":"normal","src":[{"url":"/fonts/Brand-Regular.ttf?v=1"}]},
        {"family":"Brand","weight":[700,700],"style":"normal",
         "src":[{"url":"./fonts/Brand-Bold.woff2"},{"url":"/static/BrandBold.ttf#x"}]},
        {"family":"Brand","weight":[400,400],"style":"italic","src":[{"local":"Slanted Italic"}]},
        {"family":"Ranged","src":[{"url":"/static/Letters.ttf"}]},
        {"family":"Ranged","src":[{"url":"/static/Digits.ttf"}],"unicodeRange":[[48,57]]},
        {"family":"Arial","src":[{"url":"/fonts/Brand-Regular.ttf"}]},
        {"family":"Var","weight":[100,900],"src":[{"url":"/static/Letters.ttf"}]},
        {"family":"Broken","src":[{"url":"/fonts/missing.ttf"},{"local":"No Such Face Anywhere"}]}
    ]})");

        FontAtlas atlas;
        REQUIRE(atlas.loadFonts(assets));

        CHECK(atlas.primaryFaceName(atlas.findFont("Brand", 400)) == "brand-regular");
        CHECK(atlas.primaryFaceName(atlas.findFont("Brand", 300)) == "brand-regular");
        CHECK(atlas.primaryFaceName(atlas.findFont("Brand", 700)) == "brandbold");
        CHECK(atlas.primaryFaceName(atlas.findFont("Brand", 900)) == "brandbold");
        void *italic = atlas.findFontStyled("Brand", 400, FontSlant::Italic);
        CHECK(atlas.primaryFaceName(italic) == "slanted");
        CHECK_FALSE(atlas.synthesizesOblique(italic, U'a'));
        CHECK(atlas.primaryFaceName(atlas.findFontStyled("Brand", 700, FontSlant::Italic)) == "slanted");

        void *ranged = atlas.findFont("Ranged", 400);
        CHECK(atlas.glyphFaceName(ranged, U'5') == "digits");
        CHECK(atlas.glyphFaceName(ranged, U'a') == "letters");
        CHECK(atlas.primaryFaceName(ranged) == "letters");

        CHECK(atlas.primaryFaceName(atlas.findFont("Arial", 400)) == "brand-regular");
        CHECK(atlas.primaryFaceName(atlas.findFont("Var", 650)) == "letters");
        CHECK(atlas.primaryFaceName(atlas.findFont("Broken, Brand", 400)) == "brand-regular");
    }

    TEST_CASE("font manifest loading: a malformed manifest warns and leaves the fonts directory working") {
        FontMemoryAssets assets;
        putDefaultFace(assets);
        assets.put("fonts/Brand-Bold.ttf", syntheticFont({.family = "Inner"}));
        assets.putText(kFontManifestAsset, "{not json");
        LogCapture log;
        FontAtlas atlas;
        REQUIRE(atlas.loadFonts(assets));

        CHECK(atlas.primaryFaceName(atlas.findFont("Brand", 700)) == "brand-bold");
        CHECK(log.count("is not valid JSON") == 1);
    }

    TEST_CASE("font manifest loading: one file shared by two rules loads once") {
        FontMemoryAssets assets;
        putDefaultFace(assets);
        assets.put("static/Shared.ttf", syntheticFont({.family = "Shared Face"}));
        assets.putText(kFontManifestAsset, R"({"faces":[
        {"family":"Brand","src":["/static/Shared.ttf"]},
        {"family":"Alias","src":["/static/Shared.ttf"]}
    ]})");
        LogCapture log;
        FontAtlas atlas;
        REQUIRE(atlas.loadFonts(assets));

        CHECK(atlas.primaryFaceName(atlas.findFont("Brand", 400)) == "shared");
        CHECK(atlas.primaryFaceName(atlas.findFont("Alias", 400)) == "shared");
        CHECK(log.count("from static/Shared.ttf") == 1);
    }

    TEST_CASE("font manifest loading: WOFF sources warn once per manifest, unusable rules once each") {
        FontMemoryAssets assets;
        putDefaultFace(assets);
        assets.putText(kFontManifestAsset, R"({"faces":[
        {"family":"A","src":["/fonts/a.woff2"]},
        {"family":"B","src":["/fonts/b.woff2"]}
    ]})");
        LogCapture log;
        FontAtlas atlas;
        REQUIRE(atlas.loadFonts(assets));

        CHECK(log.count("WOFF/WOFF2") == 1);
        CHECK(log.count("no usable src for @font-face family") == 2);
    }

    TEST_CASE("font manifest loading: an empty manifest is silent") {
        for (const char *manifest: {"", R"({"faces":[]})"}) {
            FontMemoryAssets assets;
            putDefaultFace(assets);
            assets.put("fonts/Brand-Bold.ttf", syntheticFont({.family = "Inner"}));
            assets.putText(kFontManifestAsset, manifest);
            LogCapture log;
            FontAtlas atlas;
            REQUIRE(atlas.loadFonts(assets));

            CHECK(atlas.primaryFaceName(atlas.findFont("Brand", 700)) == "brand-bold");
            CHECK_FALSE(log.contains(kFontManifestAsset));
            CHECK_FALSE(log.contains("@font-face"));
        }
    }

    TEST_SUITE_END();
}
