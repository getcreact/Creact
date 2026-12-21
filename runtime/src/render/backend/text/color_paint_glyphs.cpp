#include "render/backend/text/color_paint_glyphs.h"

#include "render/backend/text/colr_paint_bounds.h"
#include "render/backend/text/colr_paint_renderer.h"

#include <cmath>

namespace creact {
    namespace {
        constexpr float kRoundingSlack = 1.0f / 256.0f;
        constexpr float kMaxSide = float(ColorPaintGlyphs::kMaxBitmapSide);

        Affine2D fontToPixels(float scale) {
            return Affine2D{scale, 0.0f, 0.0f, -scale, 0.0f, 0.0f};
        }

        AffineBounds clipBoxBounds(const ClipBox &box, const Affine2D &toPixels) {
            return transformedBounds(toPixels, box.xMin, box.yMin, box.xMax - box.xMin, box.yMax - box.yMin);
        }

        bool withinReach(float value) {
            return std::isfinite(value) && std::fabs(value) <= kMaxSide * 4.0f;
        }

        bool sideFits(float side) {
            return side > 0.0f && side <= kMaxSide;
        }
    }

    ColorPaintGlyphs ColorPaintGlyphs::parse(std::span<const uint8_t> font, int faceIndex) {
        ColorPaintGlyphs out;
        out.tables_ = ColrTables::parse(font, faceIndex);

        return out;
    }

    std::optional<ColorPaintGlyphs::PixelBox> ColorPaintGlyphs::pixelBox(const stbtt_fontinfo &info, int glyph,
                                                                         const Affine2D &toPixels) const {
        const std::optional<ClipBox> clip = tables_.clipBox(glyph);
        const std::optional<AffineBounds> bounds = clip ? clipBoxBounds(*clip, toPixels)
                                                        : ColrPaintBounds(tables_, info).ofGlyph(glyph, toPixels);
        if (!bounds || !withinReach(bounds->x0) || !withinReach(bounds->y0) || !withinReach(bounds->x1) ||
            !withinReach(bounds->y1)) {
            return std::nullopt;
        }

        const float left = std::floor(bounds->x0 + kRoundingSlack);
        const float top = std::floor(bounds->y0 + kRoundingSlack);
        const float width = std::ceil(bounds->x1 - kRoundingSlack) - left;
        const float height = std::ceil(bounds->y1 - kRoundingSlack) - top;
        if (!sideFits(width) || !sideFits(height)) return std::nullopt;

        return PixelBox{int(left), int(top), int(width), int(height)};
    }

    std::optional<RgbaGlyphBitmap> ColorPaintGlyphs::rasterize(const stbtt_fontinfo &info, int glyph,
                                                               float scale) const {
        if (!has(glyph) || !(scale > 0.0f) || !std::isfinite(scale)) return std::nullopt;

        const Affine2D root = fontToPixels(scale);
        const std::optional<PixelBox> box = pixelBox(info, glyph, root);
        if (!box) return std::nullopt;

        const Affine2D toPixels = Affine2D::translation(-float(box->left), -float(box->top)) * root;
        ColrPaintRenderer renderer(tables_, info, box->width, box->height);
        const PaintLayer layer = renderer.renderGlyph(glyph, toPixels);

        return RgbaGlyphBitmap{box->left, box->top, box->width, box->height, layer.rgba8()};
    }
}
