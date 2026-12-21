#ifndef CREACT_LAYOUT_TEXT_RUN_METRICS_H
#define CREACT_LAYOUT_TEXT_RUN_METRICS_H

#include "render/measure_glyph_source.h"
#include "render/primitive_node.h"
#include "render/text_layout_cache.h"

#include <cstdint>
#include <span>
#include <vector>

namespace creact {
    struct RunFont {
        MeasureGlyphSource *glyphs;
        void *font;
        const TextStyle &style;

        float glyph(uint32_t cp) const;

        void glyphAdvances(std::span<const uint32_t> cps, std::span<GlyphAdvance> out) const;

        float advanceOf(const GlyphAdvance &g) const;

        LineMetrics metrics() const;

    private:
        float guess() const;
    };

    void *textFontHandle(MeasureGlyphSource *glyphs, const TextStyle &style);

    float tabWidthOf(const RunFont &base);

    void measureTextRuns(const TextStyle &s, const std::vector<RunFont> &fonts, TextLayoutResult &out);

    float textRunBaseline(const TextLayoutResult &r, const TextLine &line, uint16_t run);

    LineMetrics textLineMetrics(MeasureGlyphSource *glyphs, const TextStyle &style);

    float textLineAdvance(const PrimitiveNode::Paint &p, const LineMetrics &m);

    float textBaselineInLine(const PrimitiveNode::Paint &p, const LineMetrics &m);
}

#endif
