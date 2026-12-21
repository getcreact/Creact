#ifndef CREACT_RENDER_BACKEND_TEXT_SBIX_GLYPHS_H
#define CREACT_RENDER_BACKEND_TEXT_SBIX_GLYPHS_H

#include "render/backend/text/bitmap_strike.h"
#include "render/backend/text/font_table_view.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

namespace creact {
    class SbixGlyphs {
    public:
        static SbixGlyphs locate(std::span<const uint8_t> font, int faceIndex);

        bool empty() const { return strikeCount() == 0; }

        bool has(int glyph) const;

        std::optional<BitmapGlyph> find(int glyph, float pixelSize) const;

    private:
        size_t strikeCount() const;

        FontTableView strikeTable(size_t strike) const;

        FontTableView glyphData(size_t strike, int glyph) const;

        std::optional<BitmapGlyph> glyphIn(size_t strike, int glyph) const;

        FontTableView sbix_;
        int glyphCount_ = 0;
    };
}

#endif
