#ifndef CREACT_TESTS_UNIT_SYNTHETIC_BITMAP_FONT_H
#define CREACT_TESTS_UNIT_SYNTHETIC_BITMAP_FONT_H

#include "synthetic_font.h"

#include <cstdint>
#include <vector>

namespace creact::test {
    struct Rgba8 {
        uint8_t r = 0, g = 0, b = 0, a = 0;
    };

    std::vector<uint8_t> solidPng(int width, int height, Rgba8 color);

    struct StrikeImage {
        int ppem = 0;
        uint16_t glyph = 0;
        int width = 0;
        int height = 0;
        int bearingX = 0;
        int bearingY = 0;
        Rgba8 color;
    };

    std::vector<FontTable> cbdtTables(const std::vector<StrikeImage> &strikes);

    std::vector<uint8_t> sbixTable(const std::vector<StrikeImage> &strikes, uint32_t glyphCount);

    std::vector<FontTable> withoutOutlines(std::vector<FontTable> tables);

    std::vector<uint8_t> withTables(std::vector<FontTable> tables, std::vector<FontTable> extra);
}

#endif
