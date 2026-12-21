#ifndef CREACT_RENDER_BACKEND_TEXT_GLYPH_HIT_H
#define CREACT_RENDER_BACKEND_TEXT_GLYPH_HIT_H

namespace creact {
    struct FontFace;

    struct GlyphHit {
        const FontFace *face = nullptr;
        int glyphIndex = 0;
        bool colorImage = false;
    };
}

#endif
