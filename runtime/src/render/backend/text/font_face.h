#ifndef CREACT_RENDER_BACKEND_TEXT_FONT_FACE_H
#define CREACT_RENDER_BACKEND_TEXT_FONT_FACE_H

#include "render/backend/text/bitmap_glyphs.h"
#include "render/backend/text/color_glyphs.h"
#include "render/backend/text/color_paint_glyphs.h"
#include "render/backend/text/font_data.h"
#include "render/backend/text/font_tables.h"
#include "render/backend/text/pair_kerning.h"

#include <stb_truetype.h>

#include <cstdint>
#include <memory>
#include <string>

namespace creact {
    using FontBytes = std::shared_ptr<const FontData>;

    enum class GlyphArt : uint8_t { Outline, ColorLayers, ColorImage };

    struct FontFace {
        std::string name;
        FontBytes bytes;
        stbtt_fontinfo info{};
        FontTableInfo tables;
        ColorGlyphs colors;
        ColorPaintGlyphs paints;
        BitmapGlyphs bitmaps;
        PairKerning kerning;

        GlyphArt artOf(int glyph) const;

        int weight() const { return tables.nominalWeight(); }

        bool slanted() const { return tables.slant() != FontSlant::Normal; }
    };

    std::unique_ptr<FontFace> makeFontFace(const FontBytes &bytes, int index);
}

#endif
