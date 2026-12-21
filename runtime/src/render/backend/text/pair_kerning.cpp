#include "render/backend/text/pair_kerning.h"

#include "render/backend/text/font_tables.h"
#include "render/backend/text/opentype_layout.h"

#include <algorithm>
#include <bit>
#include <ranges>

namespace creact {
    namespace {
        constexpr uint16_t kPairAdjustment = 2;
        constexpr uint16_t kExtensionPositioning = 9;
        constexpr uint16_t kXPlacementAndYPlacement = 0x0003;
        constexpr uint16_t kXAdvance = 0x0004;
        constexpr uint16_t kValueRecordFields = 0x00FF;
        constexpr size_t kFeatureRecordSize = 6;
        constexpr size_t kKernPairRecordSize = 6;
        constexpr size_t kKernPairsHeaderSize = 14;
        constexpr uint16_t kHorizontalKernFormat0 = 0x0001;
        constexpr uint16_t kKernFormatAndDirection = 0xFF07;

        size_t valueRecordSize(uint16_t format) {
            return 2 * size_t(std::popcount(uint16_t(format & kValueRecordFields)));
        }

        struct ValueRecords {
            uint16_t firstFormat = 0;
            size_t pairSize = 0;

            static ValueRecords of(uint16_t firstFormat, uint16_t secondFormat) {
                return ValueRecords{firstFormat, valueRecordSize(firstFormat) + valueRecordSize(secondFormat)};
            }

            int16_t firstXAdvance(FontTableView table, size_t record) const {
                if (!(firstFormat & kXAdvance)) return 0;

                return table.i16(record + 2 * size_t(std::popcount(uint16_t(firstFormat & kXPlacementAndYPlacement))));
            }
        };

        std::vector<uint16_t> kernLookupIndices(FontTableView features) {
            std::vector<uint16_t> indices;
            for (size_t i = 0; i < features.u16(0); ++i) {
                const size_t record = 2 + i * kFeatureRecordSize;
                if (features.u32(record) != fontTag("kern")) continue;

                const FontTableView feature = features.from(features.u16(record + 4));
                for (size_t j = 0; j < feature.u16(2); ++j) indices.push_back(feature.u16(4 + j * 2));
            }
            std::ranges::sort(indices);
            const auto duplicates = std::ranges::unique(indices);
            indices.erase(duplicates.begin(), duplicates.end());

            return indices;
        }

        std::optional<FontTableView> pairSubtable(FontTableView lookup, uint16_t type, size_t offset) {
            const FontTableView subtable = lookup.from(offset);
            if (type == kPairAdjustment) return subtable;

            if (type != kExtensionPositioning || subtable.u16(0) != 1 || subtable.u16(2) != kPairAdjustment) {
                return std::nullopt;
            }

            return subtable.from(subtable.u32(4));
        }

        std::vector<FontTableView> pairSubtables(FontTableView lookup) {
            const uint16_t type = lookup.u16(0);
            std::vector<FontTableView> subtables;
            for (size_t i = 0; i < lookup.u16(4); ++i) {
                if (auto subtable = pairSubtable(lookup, type, lookup.u16(6 + i * 2))) subtables.push_back(*subtable);
            }

            return subtables;
        }

        FontTableView horizontalKernPairs(FontTableView kern) {
            if (kern.u16(0) != 0) return {};

            size_t at = 4;
            for (size_t i = 0; i < kern.u16(2); ++i) {
                const FontTableView subtable = kern.from(at);
                if ((subtable.u16(4) & kKernFormatAndDirection) == kHorizontalKernFormat0) {
                    return FontTableView{subtable.slice(kKernPairsHeaderSize, subtable.u16(6) * kKernPairRecordSize)};
                }

                if (subtable.u16(2) == 0) return {};

                at += subtable.u16(2);
            }

            return {};
        }

        std::optional<int> glyphPairAdjustment(FontTableView subtable, size_t covered, int second) {
            const ValueRecords values = ValueRecords::of(subtable.u16(4), subtable.u16(6));
            if (covered >= subtable.u16(8)) return std::nullopt;

            const FontTableView pairSet = subtable.from(subtable.u16(10 + covered * 2));
            const size_t recordSize = 2 + values.pairSize;
            const auto secondAt = [&](size_t i) { return int(pairSet.u16(2 + i * recordSize)); };
            const auto indices = std::views::iota(size_t(0), size_t(pairSet.u16(0)));
            const auto found = std::ranges::partition_point(indices, [&](size_t i) { return secondAt(i) < second; });
            if (found == indices.end() || secondAt(*found) != second) return std::nullopt;

            return values.firstXAdvance(pairSet, 2 + *found * recordSize + 2);
        }

        std::optional<int> classPairAdjustment(FontTableView subtable, int first, int second) {
            const ValueRecords values = ValueRecords::of(subtable.u16(4), subtable.u16(6));
            const size_t firstClass = glyphClass(subtable.from(subtable.u16(8)), first);
            const size_t secondClass = glyphClass(subtable.from(subtable.u16(10)), second);
            const size_t secondClasses = subtable.u16(14);
            if (firstClass >= subtable.u16(12) || secondClass >= secondClasses) return std::nullopt;

            return values.firstXAdvance(subtable, 16 + (firstClass * secondClasses + secondClass) * values.pairSize);
        }

        std::optional<int> subtableAdjustment(FontTableView subtable, int first, int second) {
            const std::optional<size_t> covered = coverageIndex(subtable.from(subtable.u16(2)), first);
            if (!covered) return std::nullopt;

            switch (subtable.u16(0)) {
                case 1: return glyphPairAdjustment(subtable, *covered, second);
                case 2: return classPairAdjustment(subtable, first, second);
                default: return std::nullopt;
            }
        }
    }

    PairKerning PairKerning::parse(std::span<const uint8_t> font, int faceIndex) {
        PairKerning out;
        const FontTableView gpos{fontTableBytes(font, faceIndex, "GPOS")};
        const FontTableView lookups = gpos.from(gpos.u16(8));
        for (const uint16_t index: kernLookupIndices(gpos.from(gpos.u16(6)))) {
            if (index >= lookups.u16(0)) continue;

            std::vector<FontTableView> subtables = pairSubtables(lookups.from(lookups.u16(2 + size_t(index) * 2)));
            if (!subtables.empty()) out.lookups_.push_back(PairLookup{std::move(subtables)});
        }
        out.kernPairs_ = horizontalKernPairs(FontTableView{fontTableBytes(font, faceIndex, "kern")});

        return out;
    }

    int PairKerning::adjustment(int first, int second) const {
        if (const std::optional<int> positioned = positioningAdjustment(first, second)) return *positioned;

        return kernTableAdjustment(first, second).value_or(0);
    }

    std::optional<int> PairKerning::positioningAdjustment(int first, int second) const {
        std::optional<int> total;
        for (const PairLookup &lookup: lookups_) {
            for (const FontTableView &subtable: lookup.subtables) {
                if (const std::optional<int> adjusted = subtableAdjustment(subtable, first, second)) {
                    total = total.value_or(0) + *adjusted;
                    break;
                }
            }
        }

        return total;
    }

    std::optional<int> PairKerning::kernTableAdjustment(int first, int second) const {
        const uint32_t key = (uint32_t(first) << 16) | uint32_t(second);
        const auto keyAt = [&](size_t i) { return kernPairs_.u32(i * kKernPairRecordSize); };
        const auto indices = std::views::iota(size_t(0), kernPairs_.bytes.size() / kKernPairRecordSize);
        const auto found = std::ranges::partition_point(indices, [&](size_t i) { return keyAt(i) < key; });
        if (found == indices.end() || keyAt(*found) != key) return std::nullopt;

        return kernPairs_.i16(*found * kKernPairRecordSize + 4);
    }
}
