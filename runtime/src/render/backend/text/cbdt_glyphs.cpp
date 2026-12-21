#include "render/backend/text/cbdt_glyphs.h"

#include "render/backend/text/font_tables.h"

namespace creact {
    namespace {
        constexpr size_t kSizesAt = 8;
        constexpr size_t kBitmapSizeBytes = 48;
        constexpr size_t kSubTableEntryBytes = 8;
        constexpr size_t kSubHeaderBytes = 8;
        constexpr size_t kBigMetricsBytes = 8;
        constexpr size_t kSmallMetricsBytes = 5;
        constexpr uint8_t kColorBitDepth = 32;
        constexpr uint32_t kMaxStrikes = 64;
        constexpr uint32_t kMaxSubTables = 4096;

        enum class ImageFormat : uint16_t { SmallMetricsPng = 17, BigMetricsPng = 18, IndexMetricsPng = 19 };

        struct BitmapSize {
            FontTableView record;

            size_t subTableArray() const { return record.u32(0); }

            uint32_t subTableCount() const { return record.u32(8); }

            int firstGlyph() const { return record.u16(40); }

            int lastGlyph() const { return record.u16(42); }

            int ppem() const { return record.u8(45); }

            bool color() const { return record.u8(46) == kColorBitDepth; }

            bool covers(int glyph) const { return color() && glyph >= firstGlyph() && glyph <= lastGlyph(); }
        };

        struct Located {
            size_t offset = 0;
            size_t length = 0;
        };

        std::optional<Located> fromOffsets32(FontTableView sub, int index) {
            const size_t at = kSubHeaderBytes + size_t(index) * 4;
            const uint32_t begin = sub.u32(at);
            const uint32_t end = sub.u32(at + 4);
            if (!sub.has(at, 8) || end <= begin) return std::nullopt;

            return Located{begin, end - begin};
        }

        std::optional<Located> fromOffsets16(FontTableView sub, int index) {
            const size_t at = kSubHeaderBytes + size_t(index) * 2;
            const uint16_t begin = sub.u16(at);
            const uint16_t end = sub.u16(at + 2);
            if (!sub.has(at, 4) || end <= begin) return std::nullopt;

            return Located{begin, size_t(end - begin)};
        }

        std::optional<Located> fromFixedSize(FontTableView sub, int index) {
            const uint32_t size = sub.u32(kSubHeaderBytes);
            if (size == 0) return std::nullopt;

            return Located{size_t(index) * size, size};
        }

        std::optional<Located> fromGlyphPairs(FontTableView sub, int glyph) {
            const uint32_t count = sub.u32(kSubHeaderBytes);
            constexpr size_t pairsAt = kSubHeaderBytes + 4;
            if (!sub.has(pairsAt, (size_t(count) + 1) * 4)) return std::nullopt;

            for (uint32_t i = 0; i < count; ++i) {
                const size_t at = pairsAt + size_t(i) * 4;
                if (sub.u16(at) != glyph) continue;

                const uint16_t begin = sub.u16(at + 2);
                const uint16_t end = sub.u16(at + 6);

                return end > begin ? std::optional(Located{begin, size_t(end - begin)}) : std::nullopt;
            }

            return std::nullopt;
        }

        std::optional<Located> fromSparseFixedSize(FontTableView sub, int glyph) {
            const uint32_t size = sub.u32(kSubHeaderBytes);
            constexpr size_t countAt = kSubHeaderBytes + 4 + kBigMetricsBytes;
            const uint32_t count = sub.u32(countAt);
            if (size == 0 || !sub.has(countAt + 4, size_t(count) * 2)) return std::nullopt;

            for (uint32_t i = 0; i < count; ++i) {
                if (sub.u16(countAt + 4 + size_t(i) * 2) == glyph) return Located{size_t(i) * size, size};
            }

            return std::nullopt;
        }

        std::optional<Located> locateInSubTable(FontTableView sub, int firstGlyph, int glyph) {
            const int index = glyph - firstGlyph;
            switch (sub.u16(0)) {
                case 1: return fromOffsets32(sub, index);
                case 2: return fromFixedSize(sub, index);
                case 3: return fromOffsets16(sub, index);
                case 4: return fromGlyphPairs(sub, glyph);
                case 5: return fromSparseFixedSize(sub, glyph);
                default: return std::nullopt;
            }
        }

        bool hasIndexMetrics(uint16_t indexFormat) {
            return indexFormat == 2 || indexFormat == 5;
        }

        BitmapSize bitmapSizeOf(const FontTableView &cblc, size_t strike) {
            return BitmapSize{cblc.from(kSizesAt + strike * kBitmapSizeBytes)};
        }

        std::optional<BitmapGlyph> placed(FontTableView metrics, std::span<const uint8_t> image, int ppem) {
            if (image.empty() || !metrics.has(0, 4)) return std::nullopt;

            const int height = metrics.u8(0);

            return BitmapGlyph{image, ppem, metrics.i8(2), height - metrics.i8(3), metrics.u8(1), height};
        }
    }

    CbdtGlyphs CbdtGlyphs::locate(std::span<const uint8_t> font, int faceIndex) {
        CbdtGlyphs out;
        out.cblc_ = FontTableView{fontTableBytes(font, faceIndex, "CBLC")};
        out.cbdt_ = FontTableView{fontTableBytes(font, faceIndex, "CBDT")};
        if (out.cbdt_.bytes.empty()) out.cblc_ = FontTableView{};

        return out;
    }

    size_t CbdtGlyphs::strikeCount() const {
        const uint32_t count = cblc_.u32(4);
        if (count > kMaxStrikes || !cblc_.has(kSizesAt, size_t(count) * kBitmapSizeBytes)) return 0;

        return count;
    }

    std::optional<CbdtGlyphs::ImageSpan> CbdtGlyphs::imageIn(size_t strike, int glyph) const {
        const BitmapSize size = bitmapSizeOf(cblc_, strike);
        if (!size.covers(glyph) || size.subTableCount() > kMaxSubTables) return std::nullopt;

        const FontTableView array = cblc_.from(size.subTableArray());
        for (uint32_t i = 0; i < size.subTableCount(); ++i) {
            const size_t at = size_t(i) * kSubTableEntryBytes;
            const int first = array.u16(at);
            if (!array.has(at, kSubTableEntryBytes) || glyph < first || glyph > array.u16(at + 2)) continue;

            const FontTableView sub = array.from(array.u32(at + 4));
            const std::optional<Located> located = locateInSubTable(sub, first, glyph);
            if (!located) return std::nullopt;

            const FontTableView metrics = hasIndexMetrics(sub.u16(0)) ? sub.from(kSubHeaderBytes + 4) : FontTableView{};

            return ImageSpan{sub.u32(4) + located->offset, located->length, sub.u16(2), metrics};
        }

        return std::nullopt;
    }

    std::optional<BitmapGlyph> CbdtGlyphs::glyphIn(size_t strike, int glyph) const {
        const std::optional<ImageSpan> span = imageIn(strike, glyph);
        if (!span || !cbdt_.has(span->offset, span->length)) return std::nullopt;

        const FontTableView data{cbdt_.slice(span->offset, span->length)};
        const int ppem = bitmapSizeOf(cblc_, strike).ppem();
        switch (ImageFormat(span->format)) {
            case ImageFormat::SmallMetricsPng:
                return placed(data, data.slice(kSmallMetricsBytes + 4, data.u32(kSmallMetricsBytes)), ppem);
            case ImageFormat::BigMetricsPng:
                return placed(data, data.slice(kBigMetricsBytes + 4, data.u32(kBigMetricsBytes)), ppem);
            case ImageFormat::IndexMetricsPng: return placed(span->indexMetrics, data.slice(4, data.u32(0)), ppem);
        }

        return std::nullopt;
    }

    bool CbdtGlyphs::has(int glyph) const {
        for (size_t strike = 0; strike < strikeCount(); ++strike) {
            if (glyphIn(strike, glyph)) return true;
        }

        return false;
    }

    std::optional<BitmapGlyph> CbdtGlyphs::find(int glyph, float pixelSize) const {
        return closestStrikeGlyph(strikeCount(), pixelSize, [&](size_t strike) { return glyphIn(strike, glyph); });
    }
}
