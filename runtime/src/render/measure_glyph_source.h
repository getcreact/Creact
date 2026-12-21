#ifndef CREACT_RENDER_MEASURE_GLYPH_SOURCE_H
#define CREACT_RENDER_MEASURE_GLYPH_SOURCE_H

#include "render/text_metrics.h"

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>

namespace creact {
    class MeasureGlyphSource {
    public:
        virtual ~MeasureGlyphSource() = default;

        virtual void *findFont([[maybe_unused]] const std::string &family, [[maybe_unused]] int weight) {
            return nullptr;
        }

        virtual void *findFontStyled(const std::string &family, int weight, [[maybe_unused]] FontSlant slant) {
            return findFont(family, weight);
        }

        virtual GlyphMetrics glyphMetrics(void *font, float size, int weight, uint32_t cp) = 0;

        virtual LineMetrics lineMetrics(void *font, float size) = 0;

        virtual float kerning([[maybe_unused]] void *font, [[maybe_unused]] float size,
                              [[maybe_unused]] uint32_t prevCp, [[maybe_unused]] uint32_t currCp) {
            return 0.0f;
        }

        virtual void glyphAdvances(void *font, float size, int weight, std::span<const uint32_t> cps,
                                   std::span<GlyphAdvance> out) {
            for (size_t i = 0; i < cps.size(); ++i) {
                const GlyphMetrics g = glyphMetrics(font, size, weight, cps[i]);
                const float kern = i > 0 ? kerning(font, size, cps[i - 1], cps[i]) : 0.0f;
                out[i] = GlyphAdvance{g.valid, g.advance, kern};
            }
        }
    };
}

#endif
