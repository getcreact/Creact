#include "file_fixtures.h"
#include "font_test_support.h"

#include "render/backend/text/font_atlas.h"
#include "render/backend/text/glyph.h"
#include "render/backend/text/system_fonts.h"

#include <doctest/doctest.h>

#include <string>

namespace creact::test {
    namespace {
        constexpr char32_t kIntegral = 0x222B;

        void putHostFaces(FontMemoryAssets &assets) {
            assets.put("fonts/host sans.ttf", syntheticFont({.family = "Host Sans"}));
            assets.put("fonts/host sans bold.ttf",
                       syntheticFont({.family = "Host Sans", .style = "Bold", .weight = 700}));
            assets.put("fonts/host serif.ttf", syntheticFont({.family = "Host Serif"}));
            assets.put("fonts/host mono.ttf", syntheticFont({.family = "Host Mono"}));
        }

        std::string primaryOf(FontAtlas &atlas, const char *family, int weight = 400) {
            return atlas.primaryFaceName(atlas.findFont(family, weight));
        }
    }

    TEST_SUITE_BEGIN("font-atlas");

    TEST_CASE("generic font families: they follow the host's system families") {
        FontMemoryAssets assets;
        putDefaultFace(assets);
        putHostFaces(assets);
        const TempDir dir("generic_font_families");
        const std::string hostFile = dir.file("HostFile.ttf");
        writeFile(hostFile, syntheticFont({.family = "Host File"}));

        FontAtlas atlas;
        atlas.setSystemFontFamilies(SystemFontFamilies{"Host Sans", "Host Serif", "Host Mono", ""});
        REQUIRE(atlas.loadFonts(assets));
        CHECK(primaryOf(atlas, "system-ui") == "host sans");
        CHECK(primaryOf(atlas, "-apple-system, sans-serif") == "host sans");
        CHECK(primaryOf(atlas, "BlinkMacSystemFont", 700) == "host sans bold");
        CHECK(primaryOf(atlas, "serif") == "host serif");
        CHECK(primaryOf(atlas, "ui-monospace") == "host mono");

        atlas.setSystemFontFamilies(SystemFontFamilies{"Host Mono", "", "", ""});
        CHECK(primaryOf(atlas, "system-ui") == "host mono");
        CHECK(primaryOf(atlas, "sans-serif") == "host mono");

        atlas.setSystemFontFamilies(SystemFontFamilies{hostFile, "Host Mono", "", ""});
        CHECK(primaryOf(atlas, "ui-sans-serif") == "host file");
        CHECK(primaryOf(atlas, "serif") == "host mono");

        atlas.setSystemFontFamilies(SystemFontFamilies{"Host Sans", "Host Serif", "Host Mono", ""});
        CHECK(primaryOf(atlas, "system-ui") == "host sans");
    }

    TEST_CASE("generic font families: the host families belong to one atlas, not to every atlas") {
        FontMemoryAssets assets;
        putDefaultFace(assets);
        putHostFaces(assets);

        FontAtlas configured;
        configured.setSystemFontFamilies(SystemFontFamilies{"Host Sans", "Host Serif", "Host Mono", ""});
        REQUIRE(configured.loadFonts(assets));
        FontAtlas other;
        REQUIRE(other.loadFonts(assets));

        CHECK(primaryOf(other, "system-ui") != "host sans");
        CHECK(primaryOf(configured, "system-ui") == "host sans");
    }

    TEST_CASE("generic font families: fangsong reaches the platform's fangsong family") {
        FontMemoryAssets assets;
        putDefaultFace(assets);
        assets.put("fonts/Song.ttf",
                   syntheticFont({.family = genericFamilyCandidates(GenericFamily::Fangsong, {}).front()}));
        FontAtlas atlas;
        REQUIRE(atlas.loadFonts(assets));
        CHECK(primaryOf(atlas, "fangsong") == "song");
    }

    TEST_CASE("generic font families: a math family inside a TTC loads its own face") {
        const std::string mathFamily = genericFamilyCandidates(GenericFamily::Math, {}).front();
        FontMemoryAssets assets;
        putDefaultFace(assets);
        const SyntheticFace math{.family = mathFamily, .coverage = {{U' ', U'~'}, {kIntegral, kIntegral}}};
        assets.put("fonts/Collection.ttc", syntheticCollection({{.family = "Brand Text"}, math}));

        FontAtlas atlas;
        REQUIRE(atlas.loadFonts(assets));
        void *mathStack = atlas.findFont(mathFamily, 400);
        CHECK(atlas.primaryFaceName(mathStack) == "collection#1");
        CHECK(primaryOf(atlas, "math") == "collection#1");
        CHECK(primaryOf(atlas, "Brand Text") == "collection");
        CHECK(atlas.glyphFaceName(mathStack, kIntegral) == "collection#1");
        CHECK(atlas.glyph(mathStack, 24.0f, 400, kIntegral, 0).hasInk());
    }

    TEST_SUITE_END();
}
