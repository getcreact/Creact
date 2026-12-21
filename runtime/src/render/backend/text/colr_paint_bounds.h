#ifndef CREACT_RENDER_BACKEND_TEXT_COLR_PAINT_BOUNDS_H
#define CREACT_RENDER_BACKEND_TEXT_COLR_PAINT_BOUNDS_H

#include "render/affine.h"
#include "render/backend/text/colr_paint.h"
#include "render/backend/text/colr_tables.h"
#include "render/backend/text/paint_walk_guard.h"

#include <stb_truetype.h>

#include <optional>

namespace creact {
    class ColrPaintBounds {
    public:
        ColrPaintBounds(const ColrTables &tables, const stbtt_fontinfo &info) : tables_(tables), info_(info) {}

        std::optional<AffineBounds> ofGlyph(int glyph, const Affine2D &transform);

    private:
        void visitGlyph(int glyph, const Affine2D &transform, int depth);

        void visit(size_t paint, const Affine2D &transform, int depth);

        void visitNode(const PaintNode &node, const Affine2D &transform, int depth);

        void include(int glyph, const Affine2D &transform);

        const ColrTables &tables_;
        const stbtt_fontinfo &info_;
        PaintWalkGuard guard_;
        std::optional<AffineBounds> bounds_;
    };
}

#endif
