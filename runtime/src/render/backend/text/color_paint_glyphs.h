#ifndef CREACT_RENDER_BACKEND_TEXT_COLOR_PAINT_GLYPHS_H
#define CREACT_RENDER_BACKEND_TEXT_COLOR_PAINT_GLYPHS_H

#include "render/affine.h"
#include "render/backend/text/colr_tables.h"
#include "render/backend/text/rgba_glyph_bitmap.h"

#include <cstdint>
#include <optional>
#include <span>

struct stbtt_fontinfo;

namespace creact {
    class ColorPaintGlyphs {
    public:
        static constexpr int kMaxBitmapSide = 1024;

        static ColorPaintGlyphs parse(std::span<const uint8_t> font, int faceIndex);

        bool empty() const { return tables_.empty(); }

        bool has(int glyph) const { return tables_.basePaint(glyph).has_value(); }

        std::optional<RgbaGlyphBitmap> rasterize(const stbtt_fontinfo &info, int glyph, float scale) const;

    private:
        struct PixelBox {
            int left = 0;
            int top = 0;
            int width = 0;
            int height = 0;
        };

        std::optional<PixelBox> pixelBox(const stbtt_fontinfo &info, int glyph, const Affine2D &toPixels) const;

        ColrTables tables_;
    };
}

#endif
