#include "render/backend/text/opentype_layout.h"

#include <algorithm>
#include <ranges>

namespace creact {
    namespace {
        constexpr size_t kGlyphIdSize = 2;
        constexpr size_t kRangeRecordSize = 6;
        constexpr size_t kTableHeaderSize = 4;
        constexpr size_t kClassArrayHeaderSize = 6;

        struct GlyphRange {
            uint16_t first = 0;
            uint16_t last = 0;
            uint16_t value = 0;
        };

        GlyphRange rangeAt(FontTableView table, size_t index) {
            const size_t at = kTableHeaderSize + index * kRangeRecordSize;

            return GlyphRange{table.u16(at), table.u16(at + 2), table.u16(at + 4)};
        }

        std::optional<GlyphRange> rangeHolding(FontTableView table, int glyph) {
            const size_t count = table.u16(2);
            if (!table.has(kTableHeaderSize, count * kRangeRecordSize)) return std::nullopt;

            const auto indices = std::views::iota(size_t(0), count);
            const auto found = std::ranges::partition_point(
                indices, [&](size_t i) { return int(rangeAt(table, i).last) < glyph; });
            if (found == indices.end()) return std::nullopt;

            const GlyphRange range = rangeAt(table, *found);

            return int(range.first) <= glyph ? std::optional(range) : std::nullopt;
        }

        std::optional<size_t> listedCoverageIndex(FontTableView coverage, int glyph) {
            const size_t count = coverage.u16(2);
            if (!coverage.has(kTableHeaderSize, count * kGlyphIdSize)) return std::nullopt;

            const auto glyphAt = [&](size_t i) { return int(coverage.u16(kTableHeaderSize + i * kGlyphIdSize)); };
            const auto indices = std::views::iota(size_t(0), count);
            const auto found = std::ranges::partition_point(indices, [&](size_t i) { return glyphAt(i) < glyph; });
            if (found == indices.end() || glyphAt(*found) != glyph) return std::nullopt;

            return *found;
        }

        std::optional<size_t> rangedCoverageIndex(FontTableView coverage, int glyph) {
            const std::optional<GlyphRange> range = rangeHolding(coverage, glyph);
            if (!range) return std::nullopt;

            return size_t(range->value) + size_t(glyph - range->first);
        }

        uint16_t arrayGlyphClass(FontTableView classDef, int glyph) {
            const int first = classDef.u16(2);
            const int count = classDef.u16(4);
            if (glyph < first || glyph >= first + count) return 0;

            return classDef.u16(kClassArrayHeaderSize + size_t(glyph - first) * kGlyphIdSize);
        }

        uint16_t rangedGlyphClass(FontTableView classDef, int glyph) {
            const std::optional<GlyphRange> range = rangeHolding(classDef, glyph);

            return range ? range->value : 0;
        }
    }

    std::optional<size_t> coverageIndex(FontTableView coverage, int glyph) {
        switch (coverage.u16(0)) {
            case 1: return listedCoverageIndex(coverage, glyph);
            case 2: return rangedCoverageIndex(coverage, glyph);
            default: return std::nullopt;
        }
    }

    uint16_t glyphClass(FontTableView classDef, int glyph) {
        switch (classDef.u16(0)) {
            case 1: return arrayGlyphClass(classDef, glyph);
            case 2: return rangedGlyphClass(classDef, glyph);
            default: return 0;
        }
    }
}
