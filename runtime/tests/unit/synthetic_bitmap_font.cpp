#include "synthetic_bitmap_font.h"

#define STB_IMAGE_WRITE_STATIC
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <stb_image_write.h>

#include <algorithm>
#include <cstdlib>
#include <utility>

namespace creact::test {
    namespace {
        constexpr uint32_t kCblcHeaderBytes = 8;
        constexpr uint32_t kBitmapSizeBytes = 48;
        constexpr uint32_t kStrikeIndexBytes = 24;
        constexpr uint32_t kSmallMetricsPng = 17;
        constexpr uint32_t kColorBitDepth = 32;

        std::vector<uint8_t> smallMetricsPng(const StrikeImage &s) {
            const std::vector<uint8_t> png = solidPng(s.width, s.height, s.color);
            BigEndian g;
            g.b = {
                uint8_t(s.height), uint8_t(s.width), uint8_t(int8_t(s.bearingX)), uint8_t(int8_t(s.bearingY)),
                uint8_t(s.width)
            };
            g.u32(uint32_t(png.size())).raw(png);

            return g.b;
        }

        void bitmapSize(BigEndian &t, const StrikeImage &s, uint32_t arrayOffset) {
            t.u32(arrayOffset).u32(kStrikeIndexBytes).u32(1).u32(0).zeros(24);
            t.u16(s.glyph).u16(s.glyph);
            t.b.push_back(uint8_t(s.ppem));
            t.b.push_back(uint8_t(s.ppem));
            t.b.push_back(uint8_t(kColorBitDepth));
            t.b.push_back(1);
        }

        void strikeIndex(BigEndian &t, const StrikeImage &s, uint32_t imageOffset, uint32_t imageLength) {
            t.u16(s.glyph).u16(s.glyph).u32(8);
            t.u16(1).u16(kSmallMetricsPng).u32(imageOffset).u32(0).u32(imageLength);
        }

        std::vector<uint8_t> sbixStrike(const StrikeImage &s, uint32_t glyphCount) {
            const std::vector<uint8_t> png = solidPng(s.width, s.height, s.color);
            const uint32_t dataAt = 4 + (glyphCount + 1) * 4;
            BigEndian t;
            t.u16(uint32_t(s.ppem)).u16(72);
            for (uint32_t g = 0; g <= glyphCount; ++g) {
                const bool after = g > s.glyph;
                t.u32(dataAt + (after ? 8 + uint32_t(png.size()) : 0));
            }

            t.i16(s.bearingX).i16(s.bearingY - s.height).tag("png ").raw(png);

            return t.b;
        }
    }

    std::vector<uint8_t> solidPng(int width, int height, Rgba8 color) {
        std::vector<uint8_t> pixels;
        for (int i = 0; i < width * height; ++i) pixels.insert(pixels.end(), {color.r, color.g, color.b, color.a});

        int length = 0;
        unsigned char *png = stbi_write_png_to_mem(pixels.data(), width * 4, width, height, 4, &length);
        std::vector<uint8_t> out(png, png + length);
        std::free(png);

        return out;
    }

    std::vector<FontTable> cbdtTables(const std::vector<StrikeImage> &strikes) {
        const auto count = uint32_t(strikes.size());
        BigEndian cblc, cbdt, index;
        cblc.u16(3).u16(0).u32(count);
        cbdt.u16(3).u16(0);
        const uint32_t indexAt = kCblcHeaderBytes + count * kBitmapSizeBytes;
        for (uint32_t i = 0; i < count; ++i) {
            const std::vector<uint8_t> image = smallMetricsPng(strikes[i]);
            bitmapSize(cblc, strikes[i], indexAt + i * kStrikeIndexBytes);
            strikeIndex(index, strikes[i], uint32_t(cbdt.b.size()), uint32_t(image.size()));
            cbdt.raw(image);
        }

        return {{"CBDT", cbdt.b}, {"CBLC", cblc.raw(index.b).b}};
    }

    std::vector<uint8_t> sbixTable(const std::vector<StrikeImage> &strikes, uint32_t glyphCount) {
        const auto count = uint32_t(strikes.size());
        BigEndian t, body;
        t.u16(1).u16(1).u32(count);
        const uint32_t firstStrikeAt = 8 + count * 4;
        for (const StrikeImage &s: strikes) {
            t.u32(firstStrikeAt + uint32_t(body.b.size()));
            body.raw(sbixStrike(s, glyphCount));
        }

        return t.raw(body.b).b;
    }

    std::vector<FontTable> withoutOutlines(std::vector<FontTable> tables) {
        std::erase_if(tables, [](const FontTable &t) { return t.first == "glyf" || t.first == "loca"; });

        return tables;
    }

    std::vector<uint8_t> withTables(std::vector<FontTable> tables, std::vector<FontTable> extra) {
        for (FontTable &table: extra) tables.push_back(std::move(table));
        std::ranges::sort(tables, {}, &FontTable::first);

        return sfnt(tables);
    }
}
