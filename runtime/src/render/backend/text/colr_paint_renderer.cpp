#include "render/backend/text/colr_paint_renderer.h"

#include "render/backend/text/coverage_raster.h"
#include "render/backend/text/glyph_outline.h"

#include <variant>

namespace creact {
    PaintLayer ColrPaintRenderer::renderGlyph(int glyph, const Affine2D &toPixels) {
        return drawColrGlyph(glyph, toPixels, 0);
    }

    PaintLayer ColrPaintRenderer::drawColrGlyph(int glyph, const Affine2D &toPixels, int depth) {
        const std::optional<size_t> paint = tables_.basePaint(glyph);
        if (!paint || !guard_.enterGlyph(glyph)) return blank();

        PaintLayer layer = draw(*paint, toPixels, depth + 1);
        guard_.leaveGlyph();

        return layer;
    }

    PaintLayer ColrPaintRenderer::draw(size_t paint, const Affine2D &toPixels, int depth) {
        if (!guard_.enter(depth)) return blank();

        return drawNode(readPaint(tables_, paint), toPixels, depth);
    }

    PaintLayer ColrPaintRenderer::drawNode(const PaintNode &node, const Affine2D &toPixels, int depth) {
        switch (node.kind) {
            case PaintKind::Layers: return drawLayers(node, toPixels, depth);
            case PaintKind::Solid: return filled(node.color);
            case PaintKind::Gradient: return drawGradient(node, toPixels);
            case PaintKind::Glyph: return drawGlyph(node, toPixels, depth);
            case PaintKind::ColrGlyph: return drawColrGlyph(node.glyph, toPixels, depth);
            case PaintKind::Transform: return draw(node.child, toPixels * node.transform, depth + 1);
            case PaintKind::Composite: return drawComposite(node, toPixels, depth);
            default: return blank();
        }
    }

    PaintLayer ColrPaintRenderer::drawLayers(const PaintNode &node, const Affine2D &toPixels, int depth) {
        PaintLayer out = blank();
        for (uint32_t i = 0; i < node.layerCount; ++i) {
            if (const std::optional<size_t> layer = tables_.layerPaint(node.firstLayer + i)) {
                compositeOnto(out, draw(*layer, toPixels, depth + 1), CompositeMode::SrcOver);
            }
        }

        return out;
    }

    PaintLayer ColrPaintRenderer::drawGlyph(const PaintNode &node, const Affine2D &toPixels, int depth) {
        const std::vector<Polyline> outline = glyphOutline(info_, node.glyph, toPixels);
        if (outline.empty()) return blank();

        PaintLayer layer = draw(node.child, toPixels, depth + 1);
        layer.mask(rasterizeCoverage(outline, width_, height_));

        return layer;
    }

    PaintLayer ColrPaintRenderer::drawComposite(const PaintNode &node, const Affine2D &toPixels, int depth) {
        PaintLayer backdrop = draw(node.backdrop, toPixels, depth + 1);
        compositeOnto(backdrop, draw(node.child, toPixels, depth + 1), node.mode);

        return backdrop;
    }

    PaintLayer ColrPaintRenderer::drawGradient(const PaintNode &node, const Affine2D &toPixels) const {
        PaintLayer out = blank();
        const std::optional<Affine2D> toPaint = toPixels.inverse();
        if (!toPaint) return out;

        for (int y = 0; y < height_; ++y) {
            for (int x = 0; x < width_; ++x) {
                const Point2D p = toPaint->apply(float(x) + 0.5f, float(y) + 0.5f);
                const std::optional<float> t = std::visit(
                    [&](const auto &geometry) { return gradientPosition(geometry, p); }, node.geometry);
                if (t) out.at(x, y) = node.colors.at(*t);
            }
        }

        return out;
    }

    PaintLayer ColrPaintRenderer::filled(const LayerPixel &color) const {
        PaintLayer out = blank();
        out.fill(color);

        return out;
    }

    PaintLayer ColrPaintRenderer::blank() const {
        return PaintLayer::cleared(width_, height_);
    }
}
