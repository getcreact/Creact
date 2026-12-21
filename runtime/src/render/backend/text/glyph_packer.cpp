#include "render/backend/text/glyph_packer.h"

#include "render/backend/text/color_glyph_art.h"
#include "render/backend/text/font_face.h"
#include "render/backend/text/glyph_plan.h"

#include <cstring>
#include <optional>

namespace creact {
    namespace {
        Glyph advanceOnly(const Glyph &metrics) {
            Glyph g;
            g.valid = metrics.valid;
            g.advance = metrics.advance;

            return g;
        }

        Glyph withArtBox(Glyph metrics, const RgbaGlyphBitmap &art) {
            metrics.w = art.width;
            metrics.h = art.height;
            metrics.bearingX = art.left;
            metrics.bearingY = art.top;

            return metrics;
        }

        void copyArt(const RgbaGlyphBitmap &art, uint8_t *dst, int stride) {
            const size_t row = size_t(art.width) * 4;
            for (int y = 0; y < art.height; ++y) {
                std::memcpy(dst + size_t(y) * size_t(stride), art.pixels.data() + size_t(y) * row, row);
            }
        }
    }

    Glyph GlyphPacker::glyph(const GlyphKey &key) {
        if (const Glyph *hit = alpha_.find(key)) return *hit;

        if (color_.allocated()) {
            if (const Glyph *hit = color_.find(key)) return *hit;
        }

        return pack(key);
    }

    template<class Draw>
    Glyph GlyphPacker::packInto(GlyphAtlasStore &store, const GlyphKey &key, const Glyph &metrics, Draw &&draw) {
        const std::optional<AtlasRect> slot = store.reserve(metrics.w, metrics.h);
        if (!slot) {
            if (!store.fits(metrics.w, metrics.h)) {
                store.remember(key, Glyph{});

                return Glyph{};
            }

            return advanceOnly(metrics);
        }

        draw(store.pixelsAt(*slot), store.stride());

        return store.place(key, metrics, *slot);
    }

    Glyph GlyphPacker::pack(const GlyphKey &key) {
        const GlyphPlan plan = planGlyph(key);
        if (plan.metrics.color) return packColor(key, plan.metrics);

        if (!plan.metrics.hasInk() || plan.metrics.layered) {
            alpha_.remember(key, plan.metrics);

            return plan.metrics;
        }

        return packInto(alpha_, key, plan.metrics,
                        [&](uint8_t *dst, int stride) { rasterizeGlyph(plan, dst, stride, scratch_); });
    }

    Glyph GlyphPacker::packColor(const GlyphKey &key, Glyph metrics) {
        const std::optional<RgbaGlyphBitmap> art = renderColorGlyph(*key.face, key.glyph, float(key.sizeBucket));
        if (!art) {
            metrics.color = false;
            alpha_.remember(key, metrics);

            return metrics;
        }

        if (!color_.allocated()) color_.allocate();

        return packInto(color_, key, withArtBox(metrics, *art),
                        [&](uint8_t *dst, int stride) { copyArt(*art, dst, stride); });
    }
}
