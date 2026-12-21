#include "render/backend/text/sbix_glyphs.h"

#include "render/backend/text/font_tables.h"

namespace creact {
    namespace {
        constexpr size_t kStrikesAt = 8;
        constexpr size_t kGlyphOffsetsAt = 4;
        constexpr size_t kGlyphHeaderBytes = 8;
        constexpr uint32_t kMaxStrikes = 64;

        bool decodable(uint32_t graphicType) {
            return graphicType == fontTag("png ") || graphicType == fontTag("jpg ");
        }

        struct PngSize {
            int width = 0;
            int height = 0;
        };

        PngSize pngSize(FontTableView image) {
            constexpr size_t kWidthAt = 16;
            constexpr size_t kHeightAt = 20;
            if (image.u32(12) != fontTag("IHDR")) return {};

            return PngSize{int(image.u16(kWidthAt + 2)), int(image.u16(kHeightAt + 2))};
        }
    }

    SbixGlyphs SbixGlyphs::locate(std::span<const uint8_t> font, int faceIndex) {
        SbixGlyphs out;
        out.sbix_ = FontTableView{fontTableBytes(font, faceIndex, "sbix")};
        out.glyphCount_ = FontTableView{fontTableBytes(font, faceIndex, "maxp")}.u16(4);

        return out;
    }

    size_t SbixGlyphs::strikeCount() const {
        const uint32_t count = sbix_.u32(4);
        if (glyphCount_ == 0 || count > kMaxStrikes || !sbix_.has(kStrikesAt, size_t(count) * 4)) return 0;

        return count;
    }

    FontTableView SbixGlyphs::strikeTable(size_t strike) const {
        return sbix_.from(sbix_.u32(kStrikesAt + strike * 4));
    }

    FontTableView SbixGlyphs::glyphData(size_t strike, int glyph) const {
        if (glyph < 0 || glyph >= glyphCount_) return {};

        const FontTableView table = strikeTable(strike);
        const size_t at = kGlyphOffsetsAt + size_t(glyph) * 4;
        const uint32_t begin = table.u32(at);
        const uint32_t end = table.u32(at + 4);
        if (!table.has(at, 8) || end < begin + kGlyphHeaderBytes) return {};

        return FontTableView{table.slice(begin, end - begin)};
    }

    std::optional<BitmapGlyph> SbixGlyphs::glyphIn(size_t strike, int glyph) const {
        FontTableView data = glyphData(strike, glyph);
        if (data.u32(4) == fontTag("dupe")) data = glyphData(strike, data.u16(kGlyphHeaderBytes));

        if (!decodable(data.u32(4))) return std::nullopt;

        const FontTableView image = data.from(kGlyphHeaderBytes);
        const PngSize size = pngSize(image);
        const int ppem = strikeTable(strike).u16(0);

        return BitmapGlyph{image.bytes, ppem, data.i16(0), -data.i16(2), size.width, size.height};
    }

    bool SbixGlyphs::has(int glyph) const {
        for (size_t strike = 0; strike < strikeCount(); ++strike) {
            if (glyphIn(strike, glyph)) return true;
        }

        return false;
    }

    std::optional<BitmapGlyph> SbixGlyphs::find(int glyph, float pixelSize) const {
        return closestStrikeGlyph(strikeCount(), pixelSize, [&](size_t strike) { return glyphIn(strike, glyph); });
    }
}
