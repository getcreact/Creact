#ifndef CREACT_RENDER_BACKEND_TEXT_COLOR_GLYPH_ART_H
#define CREACT_RENDER_BACKEND_TEXT_COLOR_GLYPH_ART_H

#include "render/backend/text/rgba_glyph_bitmap.h"

#include <optional>

namespace creact {
    struct FontFace;

    std::optional<RgbaGlyphBitmap> renderColorGlyph(const FontFace &face, int glyph, float pixelSize);
}

#endif
