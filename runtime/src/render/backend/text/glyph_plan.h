#ifndef CREACT_RENDER_BACKEND_TEXT_GLYPH_PLAN_H
#define CREACT_RENDER_BACKEND_TEXT_GLYPH_PLAN_H

#include "render/backend/text/font_library.h"
#include "render/backend/text/glyph.h"
#include "render/backend/text/glyph_key.h"
#include "render/backend/text/glyph_raster.h"

#include <cstdint>
#include <vector>

namespace creact {
    struct GlyphPlan {
        glyphraster::Pen pen;
        glyphraster::Box box;
        Glyph metrics;
    };

    GlyphKey glyphKeyForHit(const FontStack *stack, const GlyphHit &hit, float size, int weight, int subpixelPhase);

    GlyphKey glyphKeyForCodepoint(FontLibrary &fonts, FontStack *stack, float size, int weight, uint32_t cp,
                                  int subpixelPhase);

    GlyphPlan planGlyph(const GlyphKey &key);

    void rasterizeGlyph(const GlyphPlan &plan, uint8_t *dst, int dstStride, std::vector<uint8_t> &scratch);
}

#endif
