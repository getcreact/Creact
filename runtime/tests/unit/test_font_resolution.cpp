#include "file_fixtures.h"
#include "font_test_support.h"

#include "core/ascii.h"
#include "render/backend/text/font_atlas.h"
#include "render/backend/text/font_data.h"
#include "render/backend/text/font_tables.h"
#include "render/backend/text/glyph.h"
#include "render/backend/text/system_fonts.h"
#include "render/text_metrics.h"

#include <doctest/doctest.h>

#include <memory>
#include <optional>
#include <string>

namespace creact::test {
    namespace {
        constexpr char32_t kUncoveredCodepoint = 0x10FFFD;

        bool sameRect(const Glyph &a, const Glyph &b) {
            return a.valid == b.valid && a.u0 == b.u0 && a.v0 == b.v0 && a.u1 == b.u1 && a.v1 == b.v1;
        }

        FontTableInfo firstInstalledFallbackFace() {
            for (const char *path: systemFallbackFontPaths()) {
                if (std::optional<FontTableInfo> info = readFontFileTables(path, 0)) return *info;
            }

            return {};
        }

        void loadDefaultFace(FontAtlas &atlas) {
            FontMemoryAssets assets;
            putDefaultFace(assets);
            REQUIRE(atlas.loadFonts(assets));
        }
    }

    TEST_CASE("font resolution: font files are mapped, not copied") {
        const TempDir dir("font_resolution");
        const std::string path = dir.file("Mapped.ttf");
        writeFile(path, syntheticFont({.family = "Mapped"}));

        const std::shared_ptr<const FontData> data = FontData::fromFile(path);
        REQUIRE(data.get() != nullptr);
        CHECK(data->mapped());
        CHECK(fontFaceCount(data->bytes()) == 1);
        CHECK(FontData::fromFile(dir.file("no-such-font.ttf")).get() == nullptr);
    }

    TEST_SUITE_BEGIN("font-atlas");

    TEST_CASE("font resolution: a font loaded at runtime replaces cached notdef glyphs") {
        FontMemoryAssets assets;
        putDefaultFace(assets);
        FontAtlas atlas;
        REQUIRE(atlas.loadFonts(assets));
        void *font = atlas.findFont("", 400);
        REQUIRE(atlas.glyphFaceName(font, kUncoveredCodepoint) == "default");

        const SyntheticFace late{.family = "Late", .coverage = {{kUncoveredCodepoint, kUncoveredCodepoint}}};
        assets.put("extra/Late.ttf", syntheticFont(late));
        REQUIRE(atlas.loadFont(assets, "extra/Late.ttf", "late"));
        CHECK(atlas.findFont("", 400) == font);
        CHECK(atlas.glyphFaceName(font, kUncoveredCodepoint) == "late");
    }

    TEST_CASE("font resolution: handles survive unrelated loads and change when the family resolves elsewhere") {
        FontMemoryAssets assets;
        putDefaultFace(assets);
        assets.put("fonts/Brand.ttf", syntheticFont({.family = "Plain Face"}));
        FontAtlas atlas;
        REQUIRE(atlas.loadFonts(assets));
        void *brand = atlas.findFont("Brand", 700);

        assets.put("extra/Other.ttf", syntheticFont({.family = "Other Face"}));
        REQUIRE(atlas.loadFont(assets, "extra/Other.ttf", "other"));
        CHECK(atlas.findFont("Brand", 700) == brand);

        assets.put("extra/Brand-Bold.ttf", syntheticFont({.family = "Bold Face", .style = "Bold", .weight = 700}));
        REQUIRE(atlas.loadFont(assets, "extra/Brand-Bold.ttf", "brand-bold"));
        void *rebuilt = atlas.findFont("Brand", 700);
        CHECK(rebuilt != brand);
        CHECK(atlas.primaryFaceName(rebuilt) == "brand-bold");
    }

    TEST_CASE("font resolution: weights clamp to 1..1000") {
        FontAtlas atlas;
        loadDefaultFace(atlas);
        CHECK(atlas.findFont("", 0) == atlas.findFont("", 1));
        CHECK(atlas.findFont("", 5000) == atlas.findFont("", 1000));
    }

    TEST_CASE("font resolution: without a bundled default the system font is the default") {
        const FontTableInfo system = firstInstalledFallbackFace();
        REQUIRE_MESSAGE(!system.fullName.empty(), "the font-atlas suite runs only with a system font");
        const std::string systemName = asciiLowered(system.fullName);

        FontMemoryAssets assets;
        assets.put("fonts/Brand.ttf", syntheticFont({.family = "Inner"}));
        FontAtlas atlas;
        REQUIRE(atlas.loadFonts(assets));
        CHECK(atlas.primaryFaceName(atlas.findFont("", 400)) == systemName);
        CHECK(atlas.primaryFaceName(atlas.findFont("default", 400)) == systemName);
        CHECK(atlas.primaryFaceName(atlas.findFont("Brand", 400)) == "brand");

        FontAtlas withDefault;
        loadDefaultFace(withDefault);
        CHECK(withDefault.primaryFaceName(withDefault.findFont("", 400)) == "default");
    }

    TEST_CASE("font resolution: out of range subpixel phases and a null handle use the defaults") {
        FontAtlas atlas;
        loadDefaultFace(atlas);
        void *font = atlas.findFont("", 400);
        const Glyph phaseZero = atlas.glyph(font, 18.0f, 400, U'g', 0);
        REQUIRE(phaseZero.valid);
        CHECK(sameRect(atlas.glyph(font, 18.0f, 400, U'g', -1), phaseZero));
        CHECK(sameRect(atlas.glyph(font, 18.0f, 400, U'g', kSubpixelPhases), phaseZero));
        CHECK(sameRect(atlas.glyph(nullptr, 18.0f, 400, U'g', 0), phaseZero));
    }

    TEST_CASE("font resolution: line metrics carry underline, strikeout, x-height and cap height") {
        FontAtlas atlas;
        loadDefaultFace(atlas);

        const LineMetrics m = atlas.lineMetrics(atlas.findFont("", 400), 20.0f);
        CHECK(m.ascent > 0.0f);
        CHECK(m.descent > 0.0f);
        CHECK(m.underlineThickness > 0.0f);
        CHECK(m.underlinePosition > 0.0f);
        CHECK(m.underlinePosition < m.descent);
        CHECK(m.strikeoutThickness > 0.0f);
        CHECK(m.strikeoutPosition > 0.0f);
        CHECK(m.xHeight > 0.0f);
        CHECK(m.capHeight > m.xHeight);
        CHECK(m.capHeight < m.ascent);
        CHECK(m.strikeoutPosition < m.xHeight);
    }

    TEST_SUITE_END();
}
