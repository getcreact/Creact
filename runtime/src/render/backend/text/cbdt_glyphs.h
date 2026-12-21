#ifndef CREACT_RENDER_BACKEND_TEXT_CBDT_GLYPHS_H
#define CREACT_RENDER_BACKEND_TEXT_CBDT_GLYPHS_H

#include "render/backend/text/bitmap_strike.h"
#include "render/backend/text/font_table_view.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

namespace creact {
    class CbdtGlyphs {
    public:
        static CbdtGlyphs locate(std::span<const uint8_t> font, int faceIndex);

        bool empty() const { return strikeCount() == 0; }

        bool has(int glyph) const;

        std::optional<BitmapGlyph> find(int glyph, float pixelSize) const;

    private:
        struct ImageSpan {
            size_t offset = 0;
            size_t length = 0;
            uint16_t format = 0;
            FontTableView indexMetrics;
        };

        size_t strikeCount() const;

        std::optional<ImageSpan> imageIn(size_t strike, int glyph) const;

        std::optional<BitmapGlyph> glyphIn(size_t strike, int glyph) const;

        FontTableView cblc_;
        FontTableView cbdt_;
    };
}

#endif
