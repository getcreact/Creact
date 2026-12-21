#include "render/backend/text/colr_tables.h"

#include "render/backend/text/color_palette.h"
#include "render/backend/text/font_tables.h"

namespace creact {
    namespace {
        constexpr size_t kHeaderV1Size = 34;
        constexpr size_t kBaseGlyphPaintRecordSize = 6;
        constexpr size_t kClipRecordSize = 7;
        constexpr size_t kClipBoxSize = 9;

        size_t listOffset(const FontTableView &colr, size_t field) {
            const size_t offset = colr.u32(field);

            return offset != 0 && colr.has(offset, 4) ? offset : 0;
        }

        template<typename KeyAt>
        std::optional<size_t> findRecord(size_t count, int glyph, KeyAt &&firstGlyphAt) {
            size_t lo = 0;
            size_t hi = count;
            while (lo < hi) {
                const size_t mid = lo + (hi - lo) / 2;
                if (int(firstGlyphAt(mid)) <= glyph) lo = mid + 1;
                else hi = mid;
            }

            return lo == 0 ? std::nullopt : std::optional(lo - 1);
        }

        ClipBox clipBoxAt(const FontTableView &colr, size_t at) {
            return ClipBox{
                float(colr.i16(at + 1)), float(colr.i16(at + 3)), float(colr.i16(at + 5)), float(colr.i16(at + 7))
            };
        }
    }

    ColrTables ColrTables::parse(std::span<const uint8_t> font, int faceIndex) {
        ColrTables out;
        out.colr = FontTableView{fontTableBytes(font, faceIndex, "COLR")};
        if (out.colr.u16(0) < 1 || !out.colr.has(0, kHeaderV1Size)) return ColrTables{};

        out.palette = firstPalette(fontTableBytes(font, faceIndex, "CPAL"));
        out.baseGlyphList = listOffset(out.colr, 14);
        out.layerList = listOffset(out.colr, 18);
        out.clipList = listOffset(out.colr, 22);

        return out;
    }

    std::optional<size_t> ColrTables::basePaint(int glyph) const {
        if (empty()) return std::nullopt;

        const size_t count = colr.u32(baseGlyphList);
        const size_t records = baseGlyphList + 4;
        if (!colr.has(records, count * kBaseGlyphPaintRecordSize)) return std::nullopt;

        const auto glyphAt = [&](size_t i) { return colr.u16(records + i * kBaseGlyphPaintRecordSize); };
        const std::optional<size_t> found = findRecord(count, glyph, glyphAt);
        if (!found || glyphAt(*found) != glyph) return std::nullopt;

        return baseGlyphList + colr.u32(records + *found * kBaseGlyphPaintRecordSize + 2);
    }

    std::optional<size_t> ColrTables::layerPaint(uint32_t index) const {
        if (layerList == 0 || index >= colr.u32(layerList)) return std::nullopt;

        const size_t at = layerList + 4 + size_t(index) * 4;
        if (!colr.has(at, 4)) return std::nullopt;

        return layerList + colr.u32(at);
    }

    std::optional<ClipBox> ColrTables::clipBox(int glyph) const {
        if (clipList == 0 || colr.u8(clipList) != 1) return std::nullopt;

        const size_t count = colr.u32(clipList + 1);
        const size_t records = clipList + 5;
        if (!colr.has(records, count * kClipRecordSize)) return std::nullopt;

        const auto startAt = [&](size_t i) { return colr.u16(records + i * kClipRecordSize); };
        const std::optional<size_t> found = findRecord(count, glyph, startAt);
        if (!found) return std::nullopt;

        const size_t record = records + *found * kClipRecordSize;
        if (glyph > colr.u16(record + 2)) return std::nullopt;

        const size_t box = clipList + colr.u24(record + 4);
        const uint8_t format = colr.u8(box);
        if ((format != 1 && format != 2) || !colr.has(box, kClipBoxSize)) return std::nullopt;

        return clipBoxAt(colr, box);
    }
}
