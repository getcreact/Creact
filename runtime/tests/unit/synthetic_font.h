#ifndef CREACT_TESTS_UNIT_SYNTHETIC_FONT_H
#define CREACT_TESTS_UNIT_SYNTHETIC_FONT_H

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace creact::test {
    struct BigEndian {
        std::vector<uint8_t> b;

        BigEndian &u16(uint32_t v);

        BigEndian &i16(int v);

        BigEndian &u32(uint32_t v);

        BigEndian &tag(const char *t);

        BigEndian &zeros(size_t n);

        BigEndian &raw(std::span<const uint8_t> v);
    };

    using FontTable = std::pair<std::string, std::vector<uint8_t>>;

    struct NameRecord {
        uint16_t platform, encoding, language, id;
        std::vector<uint8_t> bytes;
    };

    std::vector<uint8_t> sfnt(const std::vector<FontTable> &tables, uint32_t base = 0);

    std::vector<uint8_t> fontCollection(const std::vector<std::vector<FontTable>> &faces);

    std::vector<uint8_t> os2(int version, int weight, uint16_t fsSelection);

    std::vector<uint8_t> post(int position, int thickness);

    std::vector<uint8_t> head(int unitsPerEm, uint16_t macStyle);

    std::vector<uint8_t> utf16(std::u16string_view s);

    std::vector<uint8_t> nameTable(const std::vector<NameRecord> &records);

    std::vector<uint8_t> fvarWght(float min, float def, float max);

    std::vector<uint8_t> hhea(uint32_t longMetrics);

    std::vector<uint8_t> maxp(uint32_t glyphs);

    struct CodepointRange {
        char32_t first;
        char32_t last;
    };

    struct KerningPair {
        char32_t left;
        char32_t right;
        int value;
    };

    enum class PairFormat : uint16_t { GlyphPairs = 1, ClassPairs = 2 };

    struct PairPositioning {
        PairFormat format = PairFormat::GlyphPairs;
        bool extension = false;
        std::vector<KerningPair> pairs;
    };

    struct SyntheticFace {
        std::string family = "Synthetic";
        std::string style = "Regular";
        int weight = 400;
        bool italic = false;
        int advance = 600;
        std::vector<CodepointRange> coverage = {{U' ', U'~'}};
        std::vector<CodepointRange> hollow;
        std::vector<KerningPair> kerning;
        std::optional<PairPositioning> positioning;
    };

    std::vector<FontTable> syntheticFaceTables(const SyntheticFace &face);

    std::vector<uint8_t> syntheticFont(const SyntheticFace &face);

    std::vector<uint8_t> syntheticCollection(const std::vector<SyntheticFace> &faces);
}

#endif
