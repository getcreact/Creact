#include "render/backend/text/color_glyph_art.h"

#include "render/backend/text/color_paint_glyphs.h"
#include "render/backend/text/font_face.h"
#include "render/backend/text/rgba_resample.h"
#include "render/image_decode.h"

#include <algorithm>
#include <cmath>

namespace creact {
    namespace {
        constexpr int kMaxColorGlyphSide = ColorPaintGlyphs::kMaxBitmapSide;

        int scaledSide(int strikePixels, float scale) {
            return std::max(1, int(std::lround(float(strikePixels) * scale)));
        }

        bool fitsColorAtlas(const RgbaSize &size) {
            return size.width <= kMaxColorGlyphSide && size.height <= kMaxColorGlyphSide;
        }

        std::optional<RgbaGlyphBitmap> renderBitmapGlyph(const BitmapGlyph &bitmap, float pixelSize) {
            if (bitmap.ppem <= 0 || pixelSize <= 0.0f) return std::nullopt;

            const DecodedImage image = decodeImageBytes(bitmap.image);
            if (!image) return std::nullopt;

            const RgbaSize decoded{int(image.width), int(image.height)};
            const float scale = pixelSize / float(bitmap.ppem);
            const RgbaSize box{
                bitmap.width > 0 ? bitmap.width : decoded.width, bitmap.height > 0 ? bitmap.height : decoded.height
            };
            const RgbaSize target{scaledSide(box.width, scale), scaledSide(box.height, scale)};
            if (!fitsColorAtlas(target)) return std::nullopt;

            RgbaGlyphBitmap out;
            out.left = int(std::lround(float(bitmap.left) * scale));
            out.top = int(std::lround(float(bitmap.bottom) * scale)) - target.height;
            out.width = target.width;
            out.height = target.height;
            out.pixels = resampleToPremultiplied({image.pixels.get(), image.byteSize()}, decoded, target);

            return out;
        }
    }

    std::optional<RgbaGlyphBitmap> renderColorGlyph(const FontFace &face, int glyph, float pixelSize) {
        if (face.paints.has(glyph)) {
            return face.paints.rasterize(face.info, glyph, stbtt_ScaleForMappingEmToPixels(&face.info, pixelSize));
        }

        const std::optional<BitmapGlyph> bitmap = face.bitmaps.find(glyph, pixelSize);

        return bitmap ? renderBitmapGlyph(*bitmap, pixelSize) : std::nullopt;
    }
}
