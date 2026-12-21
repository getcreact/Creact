#ifndef CREACT_RENDER_BACKEND_TEXT_GLYPH_SOURCE_H
#define CREACT_RENDER_BACKEND_TEXT_GLYPH_SOURCE_H

#include "render/backend/text/glyph.h"
#include "render/measure_glyph_source.h"
#include "render/style/color.h"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace creact {
    struct GlyphLayer {
        Glyph glyph;
        std::optional<Color> color;
    };

    class GlyphSource : public MeasureGlyphSource {
    public:
        void *findFont(const std::string &family, int weight) override = 0;

        virtual Glyph glyph(void *font, float size, int weight, uint32_t cp, int subpixelPhase) = 0;

        virtual void glyphLayers([[maybe_unused]] void *font, [[maybe_unused]] float size, [[maybe_unused]] int weight,
                                 [[maybe_unused]] uint32_t cp, [[maybe_unused]] int subpixelPhase,
                                 std::vector<GlyphLayer> &out) {
            out.clear();
        }

        GlyphMetrics glyphMetrics(void *font, float size, int weight, uint32_t cp) override {
            return glyph(font, size, weight, cp, 0);
        }

        virtual void beginFrame() {}
    };
}

#endif
