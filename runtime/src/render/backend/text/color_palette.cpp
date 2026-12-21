#include "render/backend/text/color_palette.h"

#include "render/backend/text/font_table_view.h"

namespace creact {
    namespace {
        constexpr size_t kColorRecordSize = 4;

        float channel(uint8_t value) {
            return float(value) / 255.0f;
        }
    }

    std::vector<Color> firstPalette(std::span<const uint8_t> bytes) {
        const FontTableView cpal{bytes};
        const uint16_t entries = cpal.u16(2);
        const size_t records = cpal.u32(8);
        const size_t first = size_t(cpal.u16(12)) * kColorRecordSize;
        if (cpal.u16(4) == 0 || !cpal.has(records + first, size_t(entries) * kColorRecordSize)) return {};

        std::vector<Color> palette;
        palette.reserve(entries);
        for (size_t i = 0; i < entries; ++i) {
            const size_t at = records + first + i * kColorRecordSize;
            palette.push_back(Color{
                channel(cpal.u8(at + 2)), channel(cpal.u8(at + 1)), channel(cpal.u8(at)), channel(cpal.u8(at + 3))
            });
        }

        return palette;
    }

    std::optional<Color> paletteColor(std::span<const Color> palette, uint16_t index) {
        if (index == kForegroundPaletteIndex || index >= palette.size()) return std::nullopt;

        return palette[index];
    }
}
