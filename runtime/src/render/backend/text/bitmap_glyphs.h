#ifndef CREACT_RENDER_BACKEND_TEXT_BITMAP_GLYPHS_H
#define CREACT_RENDER_BACKEND_TEXT_BITMAP_GLYPHS_H

#include "render/backend/text/bitmap_strike.h"
#include "render/backend/text/cbdt_glyphs.h"
#include "render/backend/text/sbix_glyphs.h"

#include <cstdint>
#include <optional>
#include <span>

namespace creact {
    class BitmapGlyphs {
    public:
        static BitmapGlyphs locate(std::span<const uint8_t> font, int faceIndex) {
            BitmapGlyphs out;
            out.cbdt_ = CbdtGlyphs::locate(font, faceIndex);
            out.sbix_ = SbixGlyphs::locate(font, faceIndex);

            return out;
        }

        bool empty() const { return cbdt_.empty() && sbix_.empty(); }

        bool has(int glyph) const { return cbdt_.has(glyph) || sbix_.has(glyph); }

        std::optional<BitmapGlyph> find(int glyph, float pixelSize) const {
            if (std::optional<BitmapGlyph> found = cbdt_.find(glyph, pixelSize)) return found;

            return sbix_.find(glyph, pixelSize);
        }

    private:
        CbdtGlyphs cbdt_;
        SbixGlyphs sbix_;
    };
}

#endif
