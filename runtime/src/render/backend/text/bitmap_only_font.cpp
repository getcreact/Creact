#include "render/backend/text/bitmap_only_font.h"

#include "render/backend/text/font_table_view.h"
#include "render/backend/text/font_tables.h"

namespace creact {
    namespace {
        constexpr int kNoOutlineLocations = 2;
        constexpr uint16_t kUnicodePlatform = 0;
        constexpr uint16_t kWindowsPlatform = 3;
        constexpr uint16_t kWindowsUnicodeBmp = 1;
        constexpr uint16_t kWindowsUnicodeFull = 10;

        int offsetIn(std::span<const uint8_t> font, std::span<const uint8_t> table) {
            return table.empty() ? 0 : int(table.data() - font.data());
        }

        bool mapsUnicode(uint16_t platform, uint16_t encoding) {
            return platform == kUnicodePlatform || (platform == kWindowsPlatform && (encoding == kWindowsUnicodeBmp ||
                                                                                     encoding == kWindowsUnicodeFull));
        }

        uint32_t unicodeSubtable(FontTableView cmap) {
            uint32_t chosen = 0;
            for (size_t i = 0; i < cmap.u16(2); ++i) {
                const size_t record = 4 + i * 8;
                if (cmap.has(record, 8) && mapsUnicode(cmap.u16(record), cmap.u16(record + 2))) {
                    chosen = cmap.u32(record + 4);
                }
            }

            return chosen;
        }
    }

    bool initBitmapOnlyFont(stbtt_fontinfo &info, std::span<const uint8_t> font, int faceIndex) {
        const std::span<const uint8_t> cmap = fontTableBytes(font, faceIndex, "cmap");
        const std::span<const uint8_t> maxp = fontTableBytes(font, faceIndex, "maxp");
        info = stbtt_fontinfo{};
        info.data = const_cast<unsigned char *>(font.data());
        info.fontstart = stbtt_GetFontOffsetForIndex(font.data(), faceIndex);
        info.head = offsetIn(font, fontTableBytes(font, faceIndex, "head"));
        info.hhea = offsetIn(font, fontTableBytes(font, faceIndex, "hhea"));
        info.hmtx = offsetIn(font, fontTableBytes(font, faceIndex, "hmtx"));
        info.numGlyphs = maxp.empty() ? 0xFFFF : FontTableView{maxp}.u16(4);
        info.svg = -1;
        info.indexToLocFormat = kNoOutlineLocations;
        const uint32_t subtable = unicodeSubtable(FontTableView{cmap});
        if (cmap.empty() || subtable == 0 || subtable >= cmap.size()) return false;

        info.index_map = offsetIn(font, cmap) + int(subtable);

        return info.head != 0 && info.hhea != 0 && info.hmtx != 0;
    }
}
