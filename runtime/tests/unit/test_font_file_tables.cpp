#include "file_fixtures.h"
#include "font_test_support.h"
#include "synthetic_font.h"

#include "render/backend/text/font_tables.h"

#include <doctest/doctest.h>

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace creact::test {
    TEST_CASE("font file tables: a face reads the same from memory and from a partial file read") {
        const std::vector<uint8_t> bytes = syntheticFont({.family = "Brand Sans", .style = "Bold", .weight = 700});
        const TempDir dir("font_file_tables");
        const std::string path = dir.file("BrandSans-Bold.ttf");
        writeFile(path, bytes);

        const std::optional<FontTableInfo> fromMemory = parseFontTables(bytes, 0);
        const std::optional<FontTableInfo> fromFile = readFontFileTables(path, 0);
        REQUIRE(fromMemory);
        REQUIRE(fromFile);
        const FontTableInfo &mem = *fromMemory;
        const FontTableInfo &file = *fromFile;
        CHECK(mem.family == "Brand Sans");
        CHECK(mem.weight() == 700);
        CHECK_FALSE(mem.italic());
        CHECK(mem.hasOutlines);
        CHECK(mem.underlineThickness > 0);
        CHECK(mem.xHeight > 0);
        CHECK(file.family == mem.family);
        CHECK(file.fullName == "Brand Sans Bold");
        CHECK(file.fullName == mem.fullName);
        CHECK(file.postScriptName == "BrandSans-Bold");
        CHECK(file.postScriptName == mem.postScriptName);
        CHECK(file.weight() == mem.weight());
        CHECK(file.fsSelection == mem.fsSelection);
        CHECK(file.underlinePosition == mem.underlinePosition);
    }

    TEST_CASE("font file tables: the faces of a TTC file are read without loading the file") {
        const TempDir dir("font_file_tables");
        const std::string path = dir.file("Brand.ttc");
        writeFile(path, syntheticCollection({{.family = "Brand Text"}, {.family = "Brand Math"}}));
        REQUIRE(fontFileFaceCount(path) == 2);

        const std::optional<FontTableInfo> parsed = readFontFileTables(path, 1);
        REQUIRE(parsed);
        CHECK(parsed->family == "Brand Math");
        CHECK(parsed->hasOutlines);
    }

    TEST_CASE("font file tables: a missing file has no faces and no tables") {
        CHECK_FALSE(readFontFileTables("no/such/font/file.ttf", 0));
        CHECK(fontFileFaceCount("no/such/font/file.ttf") == 0);
    }
}
