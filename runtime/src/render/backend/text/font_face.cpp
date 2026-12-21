#define STB_TRUETYPE_IMPLEMENTATION
#include "render/backend/text/font_face.h"
#undef STB_TRUETYPE_IMPLEMENTATION

#include "render/backend/text/bitmap_only_font.h"

#include <optional>
#include <span>
#include <utility>

namespace creact {
    namespace {
        bool initGlyphTables(FontFace &face, std::span<const uint8_t> data, int index, int offset) {
            if (stbtt_InitFont(&face.info, data.data(), offset)) return true;

            return face.tables.hasColorBitmaps && initBitmapOnlyFont(face.info, data, index);
        }
    }

    GlyphArt FontFace::artOf(int glyph) const {
        if (paints.has(glyph)) return GlyphArt::ColorImage;

        if (!colors.layersOf(glyph).empty()) return GlyphArt::ColorLayers;

        return bitmaps.has(glyph) ? GlyphArt::ColorImage : GlyphArt::Outline;
    }

    std::unique_ptr<FontFace> makeFontFace(const FontBytes &bytes, int index) {
        const std::span<const uint8_t> data = bytes->bytes();
        std::optional<FontTableInfo> tables = parseFontTables(data, index);
        if (!tables) return nullptr;

        auto face = std::make_unique<FontFace>();
        face->tables = std::move(*tables);

        const int offset = stbtt_GetFontOffsetForIndex(data.data(), index);
        if (offset < 0 || !initGlyphTables(*face, data, index, offset)) return nullptr;

        face->bytes = bytes;
        face->colors = ColorGlyphs::parse(data, index);
        face->paints = ColorPaintGlyphs::parse(data, index);
        face->kerning = PairKerning::parse(data, index);
        if (face->tables.hasColorBitmaps) face->bitmaps = BitmapGlyphs::locate(data, index);

        return face;
    }
}
