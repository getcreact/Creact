#ifndef CREACT_RENDER_BACKEND_TEXT_COLR_PAINT_RENDERER_H
#define CREACT_RENDER_BACKEND_TEXT_COLR_PAINT_RENDERER_H

#include "render/affine.h"
#include "render/backend/text/colr_paint.h"
#include "render/backend/text/colr_tables.h"
#include "render/backend/text/paint_layer.h"
#include "render/backend/text/paint_walk_guard.h"

#include <stb_truetype.h>

namespace creact {
    class ColrPaintRenderer {
    public:
        ColrPaintRenderer(const ColrTables &tables, const stbtt_fontinfo &info, int width, int height)
            : tables_(tables), info_(info), width_(width), height_(height) {}

        PaintLayer renderGlyph(int glyph, const Affine2D &toPixels);

    private:
        PaintLayer drawColrGlyph(int glyph, const Affine2D &toPixels, int depth);

        PaintLayer draw(size_t paint, const Affine2D &toPixels, int depth);

        PaintLayer drawNode(const PaintNode &node, const Affine2D &toPixels, int depth);

        PaintLayer drawLayers(const PaintNode &node, const Affine2D &toPixels, int depth);

        PaintLayer drawGlyph(const PaintNode &node, const Affine2D &toPixels, int depth);

        PaintLayer drawComposite(const PaintNode &node, const Affine2D &toPixels, int depth);

        PaintLayer drawGradient(const PaintNode &node, const Affine2D &toPixels) const;

        PaintLayer filled(const LayerPixel &color) const;

        PaintLayer blank() const;

        const ColrTables &tables_;
        const stbtt_fontinfo &info_;
        int width_;
        int height_;
        PaintWalkGuard guard_;
    };
}

#endif
