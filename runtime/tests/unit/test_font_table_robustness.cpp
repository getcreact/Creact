#include "font_test_support.h"
#include "synthetic_font.h"

#include "render/backend/text/font_library.h"
#include "render/backend/text/font_tables.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace creact::test {
    namespace {
        std::vector<uint8_t> cmapFormat4() {
            BigEndian t;
            t.u16(0).u16(1).u16(3).u16(1).u32(12);
            t.u16(4).u16(24).u16(0).u16(2).u16(2).u16(0).u16(0);
            t.u16(0xFFFF).u16(0).u16(0xFFFF).u16(1).u16(0);

            return t.b;
        }

        std::vector<FontTable> minimalTrueTypeTables() {
            BigEndian hmtx;
            hmtx.u16(500).i16(0);

            return {
                {"cmap", cmapFormat4()}, {"glyf", std::vector<uint8_t>(4, 0)},
                {"head", head(1000, 0)}, {"hhea", hhea(1)},
                {"hmtx", hmtx.b},        {"loca", std::vector<uint8_t>(4, 0)},
                {"maxp", maxp(1)},
            };
        }

        std::vector<FontTable> namedBoldTables() {
            return {
                {"OS/2", os2(4, 700, 0x0001 | 0x0080)},
                {"post", post(-150, 50)},
                {"head", head(1000, 0x0003)},
                {"name", nameTable({{3, 1, 0x0409, 1, utf16(u"Brand Sans Bold")}})},
                {"fvar", fvarWght(100, 400, 900)},
                {"glyf", std::vector<uint8_t>(8, 0)},
            };
        }

        uint32_t u32At(const std::vector<uint8_t> &font, size_t at) {
            return (uint32_t(font[at]) << 24) | (uint32_t(font[at + 1]) << 16) | (uint32_t(font[at + 2]) << 8) |
                   uint32_t(font[at + 3]);
        }

        size_t tablesEnd(const std::vector<uint8_t> &font) {
            const size_t tables = (size_t(font[4]) << 8) | font[5];
            size_t end = 12 + tables * 16;
            for (size_t i = 0; i < tables; ++i) {
                const size_t record = 12 + i * 16;
                end = std::max(end, size_t(u32At(font, record + 8)) + u32At(font, record + 12));
            }

            return end;
        }

        std::vector<uint8_t> firstBytes(const std::vector<uint8_t> &font, size_t n) {
            return std::vector<uint8_t>(font.begin(), font.begin() + std::ptrdiff_t(n));
        }

        void requireEveryTruncationRejected(const std::vector<uint8_t> &font) {
            const size_t needed = tablesEnd(font);
            FontMemoryAssets assets;
            assets.put("whole.ttf", font);
            REQUIRE(FontLibrary().load(assets, "whole.ttf", "whole"));

            size_t accepted = 0;
            for (size_t n = 1; n < needed; ++n) {
                assets.put("cut.ttf", firstBytes(font, n));
                if (FontLibrary().load(assets, "cut.ttf", "cut")) ++accepted;
            }

            CHECK(accepted == 0);
        }

        std::vector<uint8_t> scrambled(const std::vector<uint8_t> &font, uint32_t &seed) {
            std::vector<uint8_t> junk = font;
            for (int i = 0; i < 16; ++i) {
                seed = seed * 1103515245u + 12345u;
                junk[(seed >> 8) % junk.size()] = uint8_t(seed >> 24);
            }

            return junk;
        }
    }

    TEST_CASE("font table robustness: every copy cut before the last table ends is rejected") {
        const std::vector<uint8_t> bytes = sfnt(namedBoldTables());
        const size_t needed = tablesEnd(bytes);
        REQUIRE(parseFontTables(bytes, 0));

        size_t accepted = 0;
        for (size_t n = 0; n < needed; ++n) {
            const std::vector<uint8_t> cut = firstBytes(bytes, n);
            if (parseFontTables(cut, 0)) ++accepted;
            if (n < 12) CHECK(fontFaceCount(cut) == 0);
        }

        CHECK(accepted == 0);
    }

    TEST_CASE("font table robustness: scrambled bytes and a huge collection count never read out of bounds") {
        const std::vector<uint8_t> bytes = sfnt(namedBoldTables());
        uint32_t seed = 12345;
        for (int round = 0; round < 200; ++round) parseFontTables(scrambled(bytes, seed), 0);

        const uint8_t ttcBomb[] = {'t', 't', 'c', 'f', 0, 1, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0};
        CHECK_FALSE(parseFontTables(ttcBomb, 5));
        CHECK(fontFaceCount(ttcBomb) == 0);
    }

    TEST_CASE("font table robustness: every truncated copy of a font fails to load into the library") {
        requireEveryTruncationRejected(sfnt(minimalTrueTypeTables()));
        requireEveryTruncationRejected(syntheticFont({.kerning = {{U'A', U'V', -80}}}));
    }
}
