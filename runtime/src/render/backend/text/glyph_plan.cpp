#include "render/backend/text/glyph_plan.h"

#include <algorithm>
#include <cmath>

namespace creact {
    namespace {
        int glyphSizeBucket(float size) {
            return std::max(1, static_cast<int>(std::lround(size)));
        }
    }

    GlyphKey glyphKeyForHit(const FontStack *stack, const GlyphHit &hit, float size, int weight, int subpixelPhase) {
        if (!hit.face) return GlyphKey{};

        if (hit.colorImage) return GlyphKey{hit.face, glyphSizeBucket(size), hit.glyphIndex, false, false, 0};

        const bool heavy = glyphraster::isHeavy(weight) && !glyphraster::isHeavy(hit.face->weight());
        const bool slanted = FontLibrary::synthesizesOblique(stack, hit.face);
        const int phase = subpixelPhase >= 0 && subpixelPhase < kSubpixelPhases ? subpixelPhase : 0;

        return GlyphKey{hit.face, glyphSizeBucket(size), hit.glyphIndex, heavy, slanted, phase};
    }

    GlyphKey glyphKeyForCodepoint(FontLibrary &fonts, FontStack *stack, float size, int weight, uint32_t cp,
                                  int subpixelPhase) {
        return glyphKeyForHit(stack, fonts.glyphFor(stack, cp), size, weight, subpixelPhase);
    }

    GlyphPlan planGlyph(const GlyphKey &key) {
        GlyphPlan plan;
        if (!key.face) return plan;

        const FontFace &face = *key.face;
        const float pixelSize = static_cast<float>(key.sizeBucket);
        const GlyphArt art = face.artOf(key.glyph);
        plan.pen.info = &face.info;
        plan.pen.glyphIndex = key.glyph;
        plan.pen.scale = stbtt_ScaleForMappingEmToPixels(&face.info, pixelSize);
        plan.pen.shiftX = glyphraster::phaseShift(key.phase);
        plan.pen.outset = glyphraster::synthBoldOutset(pixelSize, key.heavy);
        plan.pen.skew = key.slanted ? glyphraster::kSynthObliqueSkew : 0.0f;

        int advance = 0, leftSideBearing = 0;
        stbtt_GetGlyphHMetrics(&face.info, plan.pen.glyphIndex, &advance, &leftSideBearing);
        plan.metrics.valid = true;
        plan.metrics.layered = art == GlyphArt::ColorLayers;
        plan.metrics.color = art == GlyphArt::ColorImage;
        plan.metrics.advance = static_cast<float>(advance) * plan.pen.scale;
        if (plan.metrics.color) return plan;

        plan.box = glyphraster::glyphBox(plan.pen);
        if (plan.box.w() <= 0 || plan.box.h() <= 0) return plan;

        plan.metrics.w = plan.box.w();
        plan.metrics.h = plan.box.h();
        plan.metrics.bearingX = plan.box.x0;
        plan.metrics.bearingY = plan.box.y0;

        return plan;
    }

    void rasterizeGlyph(const GlyphPlan &plan, uint8_t *dst, int dstStride, std::vector<uint8_t> &scratch) {
        glyphraster::rasterize(plan.pen, plan.box, dst, dstStride, scratch);
    }
}
