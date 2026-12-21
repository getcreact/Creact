#include "font_test_support.h"
#include "synthetic_font.h"

#include "render/backend/text/font_tables.h"

#include <doctest/doctest.h>

#include <cstdint>
#include <optional>
#include <vector>

namespace creact::test {
    namespace {
        std::vector<FontTable> brandTables() {
            return {
                {"OS/2", os2(4, 700, 0x0001 | 0x0080)},
                {"post", post(-150, 50)},
                {"head", head(1000, 0x0003)},
                {"name", nameTable({
                             {3, 1, 0x0409, 1, utf16(u"Brand Sans Bold")},
                             {3, 1, 0x0409, 2, utf16(u"Italic")},
                             {3, 1, 0x0407, 16, utf16(u"Marke Sans")},
                             {3, 1, 0x0409, 16, utf16(u"Brand Sans")},
                             {3, 1, 0x0409, 17, utf16(u"Bold Italic")},
                             {3, 1, 0x0409, 4, utf16(u"Brand Sans Bold Italic")},
                             {3, 1, 0x0409, 6, utf16(u"BrandSans-BoldItalic")},
                             {1, 0, 0, 1, {'M', 'a', 'c', ' ', 'N', 'a', 'm', 'e'}},
                         })},
                {"fvar", fvarWght(100, 400, 900)},
                {"glyf", std::vector<uint8_t>(8, 0)},
            };
        }

        FontTableInfo tablesOf(const std::vector<FontTable> &tables) {
            const std::optional<FontTableInfo> parsed = parseFontTables(sfnt(tables), 0);
            REQUIRE(parsed);

            return *parsed;
        }
    }

    TEST_CASE("font tables: OS/2, post, head, name and fvar are read from a synthetic face") {
        CHECK(fontFaceCount(sfnt(brandTables())) == 1);

        const FontTableInfo info = tablesOf(brandTables());
        CHECK(info.hasOs2);
        CHECK(info.weight() == 700);
        CHECK(info.italic());
        CHECK_FALSE(info.oblique());
        CHECK(info.useTypoMetrics());
        CHECK(info.typoAscender == 800);
        CHECK(info.typoDescender == -200);
        CHECK(info.typoLineGap == 90);
        CHECK(info.winAscent == 950);
        CHECK(info.winDescent == 250);
        CHECK(info.strikeoutSize == 60);
        CHECK(info.strikeoutPosition == 300);
        CHECK(info.xHeight == 520);
        CHECK(info.capHeight == 700);

        CHECK(info.hasPost);
        CHECK(info.underlinePosition == -150);
        CHECK(info.underlineThickness == 50);

        CHECK(info.hasHead);
        CHECK(info.macStyle == 0x0003);

        CHECK(info.family == "Brand Sans");
        CHECK(info.legacyFamily == "Brand Sans Bold");
        CHECK(info.fullName == "Brand Sans Bold Italic");
        CHECK(info.postScriptName == "BrandSans-BoldItalic");

        CHECK(info.hasWeightAxis);
        CHECK(info.weightDefault == doctest::Approx(400.0f));

        CHECK(info.hasOutlines);
    }

    TEST_CASE("font tables: an old OS/2 has no x-height, and the oblique bit is read") {
        const FontTableInfo info = tablesOf({{"OS/2", os2(1, 300, 0x0200)}, {"CFF ", std::vector<uint8_t>(4, 0)}});
        CHECK(info.weight() == 300);
        CHECK(info.oblique());
        CHECK_FALSE(info.italic());
        CHECK_FALSE(info.useTypoMetrics());
        CHECK(info.xHeight == 0);
        CHECK(info.capHeight == 0);
        CHECK(info.hasOutlines);
    }

    TEST_CASE("font tables: without OS/2 the weight and slant come from head.macStyle") {
        const FontTableInfo info = tablesOf({{"head", head(2048, 0x0003)}});
        CHECK_FALSE(info.hasOs2);
        CHECK(info.weight() == 700);
        CHECK(info.italic());
        CHECK_FALSE(info.hasOutlines);
    }

    TEST_CASE("font tables: Mac Roman names are the fallback, Windows names win") {
        CHECK(tablesOf({{"name", nameTable({{1, 0, 0, 1, {'C', 'a', 'f', 0x8E}}})}}).family == "Caf\xC3\xA9");

        const std::vector<NameRecord> mixed = {
            {1, 0, 0, 1, {'M', 'a', 'c'}},
            {3, 1, 0x0411, 1, utf16(u"日本")},
            {0, 3, 0, 1, utf16(u"Uni")},
        };
        CHECK(tablesOf({{"name", nameTable(mixed)}}).family == "Uni");

        const FontTableInfo surrogates = tablesOf(
            {{"name", nameTable({{3, 10, 0x0409, 4, {0xD8, 0x3D, 0xDE, 0x00}}})}});
        CHECK(surrogates.fullName == "\xF0\x9F\x98\x80");
    }

    TEST_CASE("font tables: bitmap-only colour fonts report no outlines") {
        const FontTableInfo info = tablesOf(
            {{"CBDT", std::vector<uint8_t>(8, 0)}, {"CBLC", std::vector<uint8_t>(8, 0)}});
        CHECK_FALSE(info.hasOutlines);
        CHECK(info.hasColorBitmaps);
    }

    TEST_CASE("font tables: a TTC header selects each face") {
        const std::vector<uint8_t> ttc = fontCollection({
            {{"OS/2", os2(4, 400, 0x0040)}, {"name", nameTable({{3, 1, 0x0409, 1, utf16(u"Coll One")}})}},
            {{"OS/2", os2(4, 700, 0x0020)}, {"name", nameTable({{3, 1, 0x0409, 1, utf16(u"Coll Two")}})}},
        });

        CHECK(fontFaceCount(ttc) == 2);
        const std::optional<FontTableInfo> second = parseFontTables(ttc, 1);
        REQUIRE(second);
        CHECK(second->family == "Coll Two");
        CHECK(second->weight() == 700);
        const std::optional<FontTableInfo> first = parseFontTables(ttc, 0);
        REQUIRE(first);
        CHECK(first->family == "Coll One");
        CHECK_FALSE(parseFontTables(ttc, 2));
        CHECK_FALSE(parseFontTables(ttc, -1));
    }
}
