#ifndef CREACT_TESTS_UNIT_COLR_FIXTURES_H
#define CREACT_TESTS_UNIT_COLR_FIXTURES_H

#include "synthetic_colr.h"
#include "synthetic_font.h"

#include "render/backend/text/color_paint_glyphs.h"

#include <doctest/doctest.h>
#include <stb_truetype.h>

#include <array>
#include <cstdint>
#include <optional>
#include <vector>

namespace creact::test {
    constexpr uint16_t kBoxGlyph = 1;
    constexpr uint16_t kColorGlyph = 4;
    constexpr uint16_t kSecondColorGlyph = 5;
    constexpr uint16_t kRed = 0;
    constexpr uint16_t kBlue = 1;
    constexpr float kTwoUnitsPerHundred = 0.02f;
    constexpr int kBoxLeft = 1;
    constexpr int kBoxTop = -14;
    constexpr int kBoxWidth = 10;
    constexpr int kBoxHeight = 14;

    using Rgba = std::array<int, 4>;

    inline std::vector<FontTable> boxesAndHollowColorGlyphs() {
        return syntheticFaceTables({.family = "Paint Face", .coverage = {{U'A', U'C'}}, .hollow = {{0x263A, 0x263B}}});
    }

    inline std::vector<uint8_t> colrFont(const ColrV1Spec &spec) {
        std::vector<FontTable> tables = boxesAndHollowColorGlyphs();
        tables.insert(tables.begin(), {
                                          {"COLR", colrV1(spec)},
                                          {"CPAL", cpal({{0, 0, 255, 255}, {255, 0, 0, 255}, {0, 255, 0, 255}})},
                                      });

        return sfnt(tables);
    }

    struct ColrFont {
        std::vector<uint8_t> bytes;
        stbtt_fontinfo info{};
        creact::ColorPaintGlyphs paints;

        explicit ColrFont(const ColrV1Spec &spec) : bytes(colrFont(spec)) {
            REQUIRE(stbtt_InitFont(&info, bytes.data(), 0));
            paints = creact::ColorPaintGlyphs::parse(bytes, 0);
        }

        std::optional<creact::RgbaGlyphBitmap> draw(uint16_t glyph = kColorGlyph,
                                                    float scale = kTwoUnitsPerHundred) const {
            return paints.rasterize(info, glyph, scale);
        }
    };

    inline ColrV1Spec oneGlyph(PaintPtr paint) {
        return ColrV1Spec{.bases = {{kColorGlyph, std::move(paint)}}};
    }

    inline PaintPtr solidBox(uint16_t palette) {
        return glyphPaint(kBoxGlyph, solidPaint(palette));
    }

    inline Rgba pixel(const creact::RgbaGlyphBitmap &bitmap, int penX, int penY) {
        const int x = penX - bitmap.left;
        const int y = penY - bitmap.top;
        if (x < 0 || y < 0 || x >= bitmap.width || y >= bitmap.height) return Rgba{};

        const size_t at = (size_t(y) * size_t(bitmap.width) + size_t(x)) * 4;

        return Rgba{bitmap.pixels[at], bitmap.pixels[at + 1], bitmap.pixels[at + 2], bitmap.pixels[at + 3]};
    }

    inline Rgba boxCenter(const creact::RgbaGlyphBitmap &bitmap) {
        return pixel(bitmap, kBoxLeft + kBoxWidth / 2, kBoxTop + kBoxHeight / 2);
    }
}

#endif
