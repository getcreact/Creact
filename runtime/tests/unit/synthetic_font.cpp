#include "synthetic_font.h"

#include <algorithm>
#include <ranges>

namespace creact::test {
    namespace {
        constexpr int kUnitsPerEm = 1000;
        constexpr int kSideBearing = 50;
        constexpr int kInkTop = 700;
        constexpr uint16_t kFsItalic = 0x0001;
        constexpr uint16_t kFsBold = 0x0020;
        constexpr uint16_t kFsRegular = 0x0040;
        constexpr uint16_t kFsUseTypoMetrics = 0x0080;
        constexpr uint16_t kMacBold = 0x0001;
        constexpr uint16_t kMacItalic = 0x0002;
        constexpr uint16_t kValueXPlacement = 0x0001;
        constexpr uint16_t kValueXAdvance = 0x0004;
        constexpr uint16_t kPairAdjustmentLookup = 2;
        constexpr uint16_t kExtensionLookup = 9;

        uint32_t paddedSize(size_t size) {
            return (uint32_t(size) + 3) & ~3u;
        }

        uint32_t rangeSize(const CodepointRange &range) {
            return uint32_t(range.last - range.first + 1);
        }

        uint32_t inkedGlyphCount(const SyntheticFace &face) {
            uint32_t count = 1;
            for (const CodepointRange &range: face.coverage) count += rangeSize(range);

            return count;
        }

        uint32_t glyphCount(const SyntheticFace &face) {
            uint32_t count = inkedGlyphCount(face);
            for (const CodepointRange &range: face.hollow) count += rangeSize(range);

            return count;
        }

        struct MappedRange {
            CodepointRange codepoints;
            uint32_t firstGlyph = 0;
        };

        std::vector<MappedRange> mappedRanges(const SyntheticFace &face) {
            std::vector<MappedRange> mapped;
            uint32_t glyph = 1;
            for (const auto *ranges: {&face.coverage, &face.hollow}) {
                for (const CodepointRange &range: *ranges) {
                    mapped.push_back(MappedRange{range, glyph});
                    glyph += rangeSize(range);
                }
            }
            std::ranges::sort(mapped, {}, [](const MappedRange &m) { return m.codepoints.first; });

            return mapped;
        }

        uint32_t glyphOf(const SyntheticFace &face, char32_t cp) {
            uint32_t glyph = 1;
            for (const CodepointRange &range: face.coverage) {
                if (cp >= range.first && cp <= range.last) return glyph + uint32_t(cp - range.first);

                glyph += rangeSize(range);
            }

            return 0;
        }

        bool isBold(const SyntheticFace &face) {
            return face.weight >= 700;
        }

        uint16_t fsSelectionOf(const SyntheticFace &face) {
            uint16_t bits = kFsUseTypoMetrics;
            if (face.italic) bits |= kFsItalic;
            if (isBold(face)) bits |= kFsBold;
            if (!face.italic && !isBold(face)) bits |= kFsRegular;

            return bits;
        }

        uint16_t macStyleOf(const SyntheticFace &face) {
            return uint16_t((isBold(face) ? kMacBold : 0) | (face.italic ? kMacItalic : 0));
        }

        std::u16string widened(std::string_view ascii) {
            return {ascii.begin(), ascii.end()};
        }

        std::string fullNameOf(const SyntheticFace &face) {
            return face.style == "Regular" ? face.family : face.family + " " + face.style;
        }

        std::string postScriptNameOf(const SyntheticFace &face) {
            std::string name;
            for (char c: face.family + "-" + face.style) {
                if (c != ' ') name.push_back(c);
            }

            return name;
        }

        std::vector<uint8_t> faceNames(const SyntheticFace &face) {
            const auto record = [](uint16_t id, std::string_view text) {
                return NameRecord{3, 1, 0x0409, id, utf16(widened(text))};
            };

            return nameTable({
                record(1, face.family),
                record(2, face.style),
                record(4, fullNameOf(face)),
                record(6, postScriptNameOf(face)),
            });
        }

        std::vector<uint8_t> segmentedCoverage(const SyntheticFace &face) {
            const std::vector<MappedRange> mapped = mappedRanges(face);
            BigEndian groups;
            for (const MappedRange &m: mapped) groups.u32(m.codepoints.first).u32(m.codepoints.last).u32(m.firstGlyph);

            BigEndian t;
            t.u16(0).u16(1).u16(3).u16(10).u32(12);
            t.u16(12).u16(0).u32(16 + uint32_t(groups.b.size())).u32(0).u32(uint32_t(mapped.size()));

            return t.raw(groups.b).b;
        }

        std::vector<uint8_t> boxGlyph(int advance) {
            const int right = advance - kSideBearing;
            BigEndian g;
            g.i16(1).i16(kSideBearing).i16(0).i16(right).i16(kInkTop);
            g.u16(3).u16(0);
            g.raw(std::vector<uint8_t>(4, 0x01));
            g.i16(kSideBearing).i16(0).i16(right - kSideBearing).i16(0);
            g.i16(0).i16(kInkTop).i16(0).i16(-kInkTop);

            return g.b;
        }

        std::pair<std::vector<uint8_t>, std::vector<uint8_t>> boxGlyphs(const SyntheticFace &face) {
            const std::vector<uint8_t> glyph = boxGlyph(face.advance);
            BigEndian glyf, loca;
            for (uint32_t i = 0; i < glyphCount(face); ++i) {
                loca.u16(uint32_t(glyf.b.size() / 2));
                if (i < inkedGlyphCount(face)) glyf.raw(glyph);
            }
            loca.u16(uint32_t(glyf.b.size() / 2));

            return {glyf.b, loca.b};
        }

        std::vector<uint8_t> horizontalMetrics(const SyntheticFace &face) {
            BigEndian t;
            t.u16(uint32_t(face.advance)).i16(kSideBearing);
            for (uint32_t i = 1; i < glyphCount(face); ++i) t.i16(kSideBearing);

            return t.b;
        }

        std::vector<uint8_t> kerningPairs(const SyntheticFace &face) {
            std::vector<std::pair<uint32_t, int>> pairs;
            for (const KerningPair &pair: face.kerning) {
                pairs.emplace_back((glyphOf(face, pair.left) << 16) | glyphOf(face, pair.right), pair.value);
            }
            std::ranges::sort(pairs);

            BigEndian t;
            t.u16(0).u16(1);
            t.u16(0).u16(uint32_t(14 + pairs.size() * 6)).u16(1);
            t.u16(uint32_t(pairs.size())).u16(6).u16(0).u16(0);
            for (const auto &[glyphs, value]: pairs) t.u32(glyphs).i16(value);

            return t.b;
        }

        struct GlyphPair {
            uint16_t left = 0;
            uint16_t right = 0;
            int value = 0;

            auto operator<=>(const GlyphPair &) const = default;
        };

        std::vector<GlyphPair> glyphPairs(const SyntheticFace &face, const std::vector<KerningPair> &pairs) {
            std::vector<GlyphPair> glyphs;
            for (const KerningPair &pair: pairs) {
                glyphs.push_back({uint16_t(glyphOf(face, pair.left)), uint16_t(glyphOf(face, pair.right)), pair.value});
            }
            std::ranges::sort(glyphs);

            return glyphs;
        }

        std::vector<uint16_t> distinctGlyphs(const std::vector<GlyphPair> &pairs, uint16_t GlyphPair::*side) {
            std::vector<uint16_t> glyphs;
            for (const GlyphPair &pair: pairs) glyphs.push_back(pair.*side);
            std::ranges::sort(glyphs);
            const auto duplicates = std::ranges::unique(glyphs);
            glyphs.erase(duplicates.begin(), duplicates.end());

            return glyphs;
        }

        uint32_t classOf(const std::vector<uint16_t> &glyphs, uint16_t glyph) {
            const auto found = std::ranges::find(glyphs, glyph);

            return found == glyphs.end() ? 0 : uint32_t(found - glyphs.begin()) + 1;
        }

        int pairValue(const std::vector<GlyphPair> &pairs, uint16_t left, uint16_t right) {
            const auto found = std::ranges::find_if(
                pairs, [&](const GlyphPair &p) { return p.left == left && p.right == right; });

            return found == pairs.end() ? 0 : found->value;
        }

        BigEndian &listedCoverage(BigEndian &t, const std::vector<uint16_t> &glyphs) {
            t.u16(1).u16(uint32_t(glyphs.size()));
            for (uint16_t glyph: glyphs) t.u16(glyph);

            return t;
        }

        BigEndian &glyphRanges(BigEndian &t, const std::vector<uint16_t> &glyphs, uint32_t firstValue) {
            t.u16(2).u16(uint32_t(glyphs.size()));
            for (size_t i = 0; i < glyphs.size(); ++i) t.u16(glyphs[i]).u16(glyphs[i]).u16(firstValue + uint32_t(i));

            return t;
        }

        BigEndian &arrayClasses(BigEndian &t, const std::vector<uint16_t> &glyphs) {
            const uint16_t first = glyphs.front();
            t.u16(1).u16(first).u16(uint32_t(glyphs.back() - first + 1));
            for (uint16_t glyph = first; glyph <= glyphs.back(); ++glyph) t.u16(classOf(glyphs, glyph));

            return t;
        }

        std::vector<uint8_t> glyphPairAdjustments(const std::vector<GlyphPair> &pairs) {
            const std::vector<uint16_t> lefts = distinctGlyphs(pairs, &GlyphPair::left);
            const uint32_t headerSize = 10 + 2 * uint32_t(lefts.size());
            BigEndian sets;
            std::vector<uint32_t> setOffsets;
            for (uint16_t left: lefts) {
                setOffsets.push_back(headerSize + uint32_t(sets.b.size()));
                auto row = pairs | std::views::filter([&](const GlyphPair &p) { return p.left == left; });
                sets.u16(uint32_t(std::ranges::distance(row)));
                for (const GlyphPair &pair: row) sets.u16(pair.right).i16(pair.value).i16(0);
            }

            BigEndian t;
            t.u16(1).u16(headerSize + uint32_t(sets.b.size())).u16(kValueXAdvance).u16(kValueXPlacement);
            t.u16(uint32_t(lefts.size()));
            for (uint32_t offset: setOffsets) t.u16(offset);
            t.raw(sets.b);

            return listedCoverage(t, lefts).b;
        }

        std::vector<uint8_t> classPairAdjustments(const std::vector<GlyphPair> &pairs) {
            const std::vector<uint16_t> lefts = distinctGlyphs(pairs, &GlyphPair::left);
            const std::vector<uint16_t> rights = distinctGlyphs(pairs, &GlyphPair::right);
            const uint32_t firstClasses = uint32_t(lefts.size()) + 1;
            const uint32_t secondClasses = uint32_t(rights.size()) + 1;
            const uint32_t coverageAt = 16 + firstClasses * secondClasses * 4;
            const uint32_t firstClassesAt = coverageAt + 4 + 6 * uint32_t(lefts.size());
            const uint32_t secondClassesAt = firstClassesAt + 4 + 6 * uint32_t(lefts.size());

            BigEndian t;
            t.u16(2).u16(coverageAt).u16(kValueXPlacement | kValueXAdvance).u16(0);
            t.u16(firstClassesAt).u16(secondClassesAt).u16(firstClasses).u16(secondClasses);
            for (uint32_t first = 0; first < firstClasses; ++first) {
                for (uint32_t second = 0; second < secondClasses; ++second) {
                    const bool listed = first > 0 && second > 0;
                    t.i16(0).i16(listed ? pairValue(pairs, lefts[first - 1], rights[second - 1]) : 0);
                }
            }
            glyphRanges(t, lefts, 0);
            glyphRanges(t, lefts, 1);

            return arrayClasses(t, rights).b;
        }

        std::vector<uint8_t> pairLookup(const SyntheticFace &face, const PairPositioning &positioning) {
            const std::vector<GlyphPair> pairs = glyphPairs(face, positioning.pairs);
            const bool byClass = positioning.format == PairFormat::ClassPairs;
            BigEndian t;
            t.u16(positioning.extension ? kExtensionLookup : kPairAdjustmentLookup).u16(0).u16(1).u16(8);
            if (positioning.extension) t.u16(1).u16(kPairAdjustmentLookup).u32(8);

            return t.raw(byClass ? classPairAdjustments(pairs) : glyphPairAdjustments(pairs)).b;
        }

        std::vector<uint8_t> pairPositioning(const SyntheticFace &face, const PairPositioning &positioning) {
            BigEndian scripts, features, lookups;
            scripts.u16(1).tag("DFLT").u16(8).u16(4).u16(0).u16(0).u16(0xFFFF).u16(1).u16(0);
            features.u16(1).tag("kern").u16(8).u16(0).u16(1).u16(0);
            lookups.u16(1).u16(4).raw(pairLookup(face, positioning));
            const uint32_t scriptsAt = 10;
            const uint32_t featuresAt = scriptsAt + uint32_t(scripts.b.size());
            const uint32_t lookupsAt = featuresAt + uint32_t(features.b.size());

            BigEndian t;
            t.u16(1).u16(0).u16(scriptsAt).u16(featuresAt).u16(lookupsAt);

            return t.raw(scripts.b).raw(features.b).raw(lookups.b).b;
        }
    }

    BigEndian &BigEndian::u16(uint32_t v) {
        b.push_back(uint8_t(v >> 8));
        b.push_back(uint8_t(v));

        return *this;
    }

    BigEndian &BigEndian::i16(int v) {
        return u16(uint32_t(uint16_t(int16_t(v))));
    }

    BigEndian &BigEndian::u32(uint32_t v) {
        return u16(v >> 16).u16(v & 0xFFFF);
    }

    BigEndian &BigEndian::tag(const char *t) {
        for (int i = 0; i < 4; ++i) b.push_back(uint8_t(t[i]));

        return *this;
    }

    BigEndian &BigEndian::zeros(size_t n) {
        b.insert(b.end(), n, 0);

        return *this;
    }

    BigEndian &BigEndian::raw(std::span<const uint8_t> v) {
        b.insert(b.end(), v.begin(), v.end());

        return *this;
    }

    std::vector<uint8_t> sfnt(const std::vector<FontTable> &tables, uint32_t base) {
        BigEndian out;
        out.u32(0x00010000).u16(uint32_t(tables.size())).u16(0).u16(0).u16(0);
        uint32_t offset = base + 12 + uint32_t(tables.size()) * 16;
        for (const FontTable &t: tables) {
            out.tag(t.first.c_str()).u32(0).u32(offset).u32(uint32_t(t.second.size()));
            offset += paddedSize(t.second.size());
        }

        for (const FontTable &t: tables) {
            out.raw(t.second);
            out.zeros(paddedSize(t.second.size()) - t.second.size());
        }

        return out.b;
    }

    std::vector<uint8_t> fontCollection(const std::vector<std::vector<FontTable>> &faces) {
        const uint32_t headerSize = 12 + uint32_t(faces.size()) * 4;
        BigEndian header, body;
        header.tag("ttcf").u32(0x00010000).u32(uint32_t(faces.size()));
        for (const std::vector<FontTable> &tables: faces) {
            const uint32_t offset = headerSize + uint32_t(body.b.size());
            header.u32(offset);
            body.raw(sfnt(tables, offset));
        }

        return header.raw(body.b).b;
    }

    std::vector<uint8_t> os2(int version, int weight, uint16_t fsSelection) {
        BigEndian t;
        t.u16(uint32_t(version)).i16(500).u16(uint32_t(weight)).u16(5).u16(0);
        t.zeros(16);
        t.i16(60).i16(300);
        t.i16(0).zeros(10);
        t.zeros(16).tag("TEST");
        t.u16(fsSelection).u16(32).u16(0xFFFF);
        t.i16(800).i16(-200).i16(90);
        t.u16(950).u16(250);
        if (version >= 1) t.zeros(8);
        if (version >= 2) t.i16(520).i16(700).u16(0).u16(32).u16(0);

        return t.b;
    }

    std::vector<uint8_t> post(int position, int thickness) {
        BigEndian t;
        t.u32(0x00030000).u32(0).i16(position).i16(thickness).zeros(20);

        return t.b;
    }

    std::vector<uint8_t> head(int unitsPerEm, uint16_t macStyle) {
        BigEndian t;
        t.u32(0x00010000).u32(0).u32(0).u32(0x5F0F3CF5).u16(0).u16(uint32_t(unitsPerEm));
        t.zeros(16).zeros(8);
        t.u16(macStyle).u16(8).i16(2).i16(0).i16(0);

        return t.b;
    }

    std::vector<uint8_t> utf16(std::u16string_view s) {
        std::vector<uint8_t> out;
        for (char16_t c: s) {
            out.push_back(uint8_t(c >> 8));
            out.push_back(uint8_t(c));
        }

        return out;
    }

    std::vector<uint8_t> nameTable(const std::vector<NameRecord> &records) {
        BigEndian t;
        t.u16(0).u16(uint32_t(records.size())).u16(uint32_t(6 + records.size() * 12));
        std::vector<uint8_t> storage;
        for (const NameRecord &r: records) {
            t.u16(r.platform)
                .u16(r.encoding)
                .u16(r.language)
                .u16(r.id)
                .u16(uint32_t(r.bytes.size()))
                .u16(uint32_t(storage.size()));
            storage.insert(storage.end(), r.bytes.begin(), r.bytes.end());
        }

        return t.raw(storage).b;
    }

    std::vector<uint8_t> fvarWght(float min, float def, float max) {
        BigEndian t;
        t.u16(1).u16(0).u16(16).u16(2).u16(1).u16(20).u16(0).u16(0);
        t.tag("wght")
            .u32(uint32_t(int32_t(min * 65536)))
            .u32(uint32_t(int32_t(def * 65536)))
            .u32(uint32_t(int32_t(max * 65536)))
            .u16(0)
            .u16(256);

        return t.b;
    }

    std::vector<uint8_t> hhea(uint32_t longMetrics) {
        BigEndian t;
        t.u32(0x00010000).i16(800).i16(-200).i16(0).u16(500);
        t.zeros(22).u16(longMetrics);

        return t.b;
    }

    std::vector<uint8_t> maxp(uint32_t glyphs) {
        BigEndian t;
        t.u32(0x00005000).u16(glyphs);

        return t.b;
    }

    std::vector<FontTable> syntheticFaceTables(const SyntheticFace &face) {
        auto [glyf, loca] = boxGlyphs(face);
        std::vector<FontTable> tables = {
            {"OS/2", os2(4, face.weight, fsSelectionOf(face))},
            {"cmap", segmentedCoverage(face)},
            {"glyf", std::move(glyf)},
            {"head", head(kUnitsPerEm, macStyleOf(face))},
            {"hhea", hhea(1)},
            {"hmtx", horizontalMetrics(face)},
        };
        if (face.positioning) tables.insert(tables.begin(), {"GPOS", pairPositioning(face, *face.positioning)});
        if (!face.kerning.empty()) tables.emplace_back("kern", kerningPairs(face));
        tables.emplace_back("loca", std::move(loca));
        tables.emplace_back("maxp", maxp(glyphCount(face)));
        tables.emplace_back("name", faceNames(face));
        tables.emplace_back("post", post(-150, 50));

        return tables;
    }

    std::vector<uint8_t> syntheticFont(const SyntheticFace &face) {
        return sfnt(syntheticFaceTables(face));
    }

    std::vector<uint8_t> syntheticCollection(const std::vector<SyntheticFace> &faces) {
        std::vector<std::vector<FontTable>> tables;
        for (const SyntheticFace &face: faces) tables.push_back(syntheticFaceTables(face));

        return fontCollection(tables);
    }
}
