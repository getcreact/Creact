#include "render/backend/text/colr_paint_bounds.h"

#include "render/backend/text/glyph_outline.h"

namespace creact {
    std::optional<AffineBounds> ColrPaintBounds::ofGlyph(int glyph, const Affine2D &transform) {
        bounds_.reset();
        visitGlyph(glyph, transform, 0);

        return bounds_;
    }

    void ColrPaintBounds::visitGlyph(int glyph, const Affine2D &transform, int depth) {
        const std::optional<size_t> paint = tables_.basePaint(glyph);
        if (!paint || !guard_.enterGlyph(glyph)) return;

        visit(*paint, transform, depth + 1);
        guard_.leaveGlyph();
    }

    void ColrPaintBounds::visit(size_t paint, const Affine2D &transform, int depth) {
        if (guard_.enter(depth)) visitNode(readPaint(tables_, paint), transform, depth);
    }

    void ColrPaintBounds::visitNode(const PaintNode &node, const Affine2D &transform, int depth) {
        switch (node.kind) {
            case PaintKind::Layers:
                for (uint32_t i = 0; i < node.layerCount; ++i) {
                    if (const std::optional<size_t> layer = tables_.layerPaint(node.firstLayer + i)) {
                        visit(*layer, transform, depth + 1);
                    }
                }
                break;
            case PaintKind::Glyph: include(node.glyph, transform); break;
            case PaintKind::ColrGlyph: visitGlyph(node.glyph, transform, depth); break;
            case PaintKind::Transform: visit(node.child, transform * node.transform, depth + 1); break;
            case PaintKind::Composite:
                visit(node.child, transform, depth + 1);
                visit(node.backdrop, transform, depth + 1);
                break;
            default: break;
        }
    }

    void ColrPaintBounds::include(int glyph, const Affine2D &transform) {
        const std::optional<AffineBounds> outline = outlineBounds(glyphOutline(info_, glyph, transform));
        if (outline) bounds_ = bounds_ ? unite(*bounds_, *outline) : *outline;
    }
}
