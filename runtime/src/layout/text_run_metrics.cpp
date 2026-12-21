#include "layout/text_run_metrics.h"

#include "layout/text_metrics.h"
#include "render/text_style.h"

namespace creact {
    namespace {
        using Paint = PrimitiveNode::Paint;

        LineMetrics lineMetricsOf(MeasureGlyphSource *glyphs, void *font, const TextStyle &style) {
            LineMetrics m;
            if (glyphs) m = glyphs->lineMetrics(font, style.size);

            if (m.ascent + m.descent <= 0.0f) {
                m.ascent = style.size * 0.8f;
                m.descent = style.size * 0.2f;
                m.lineGap = style.size * 0.2f;
            }

            return m;
        }

        float verticalShift(const VerticalAlignSpec &va, const TextRunMetrics &rm, const TextRunMetrics &pm,
                            float parentSize, float parentXHeight, float line) {
            switch (va.kind) {
                case VerticalAlignKind::Sub: return -(parentSize / 5.0f + 1.0f);
                case VerticalAlignKind::Super: return parentSize / 3.0f + 1.0f;
                case VerticalAlignKind::TextTop: return pm.ascent - rm.above;
                case VerticalAlignKind::TextBottom: return rm.below - pm.descent;
                case VerticalAlignKind::Middle: return parentXHeight * 0.5f + (rm.below - rm.above) * 0.5f;
                case VerticalAlignKind::Length: return va.value;
                case VerticalAlignKind::Percent: return line * va.value / 100.0f;
                case VerticalAlignKind::Top:
                case VerticalAlignKind::Bottom:
                case VerticalAlignKind::Baseline: return 0.0f;
            }

            return 0.0f;
        }

        TextRunMetrics metricsWithLeading(const LineMetrics &m, float line) {
            const float halfLeading = (line - (m.ascent + m.descent)) * 0.5f;
            TextRunMetrics rm;
            rm.ascent = m.ascent;
            rm.descent = m.descent;
            rm.above = m.ascent + halfLeading;
            rm.below = m.descent + halfLeading;

            return rm;
        }
    }

    float RunFont::guess() const {
        return style.size * (style.weight >= kFontWeightSemiBold ? 0.72f : 0.62f) + 1.0f;
    }

    float RunFont::glyph(uint32_t cp) const {
        if (!glyphs) return guess();

        const GlyphMetrics g = glyphs->glyphMetrics(font, style.size, style.weight, cp);

        return g.valid ? g.advance : guess();
    }

    void RunFont::glyphAdvances(std::span<const uint32_t> cps, std::span<GlyphAdvance> out) const {
        if (glyphs) glyphs->glyphAdvances(font, style.size, style.weight, cps, out);
    }

    float RunFont::advanceOf(const GlyphAdvance &g) const {
        return g.valid ? g.advance : guess();
    }

    LineMetrics RunFont::metrics() const {
        return lineMetricsOf(glyphs, font, style);
    }

    void *textFontHandle(MeasureGlyphSource *glyphs, const TextStyle &style) {
        if (!glyphs) return nullptr;

        return glyphs->findFontStyled(style.family, style.weight, style.slant);
    }

    float tabWidthOf(const RunFont &base) {
        const TextStyle &s = base.style;
        if (s.tabSizePx) return s.tabSize;

        return s.tabSize * (base.glyph(' ') + s.letterSpacing + s.wordSpacing);
    }

    void measureTextRuns(const TextStyle &s, const std::vector<RunFont> &fonts, TextLayoutResult &out) {
        const size_t n = s.runs.size();
        out.runMetrics.assign(n, TextRunMetrics{});
        std::vector<float> xHeight(n, 0.0f);
        for (size_t i = 0; i < n; ++i) {
            const TextRunStyle &run = s.runs[i];
            const LineMetrics m = fonts[i].metrics();
            const float line = resolveLineAdvance(run.lineHeightUnit, run.lineHeightValue, run.size,
                                                  m.ascent + m.descent + m.lineGap);
            TextRunMetrics &rm = out.runMetrics[i];
            rm = metricsWithLeading(m, line);
            xHeight[i] = m.xHeight > 0.0f ? m.xHeight : run.size * 0.5f;
            if (i == 0) continue;

            const size_t parent = run.parent < i ? run.parent : 0;
            const TextRunMetrics &pm = out.runMetrics[parent];
            const VerticalAlignSpec &va = run.verticalAlign;
            rm.lineTop = va.kind == VerticalAlignKind::Top;
            rm.lineBottom = va.kind == VerticalAlignKind::Bottom;
            rm.raise = pm.raise + verticalShift(va, rm, pm, s.runs[parent].size, xHeight[parent], line);
        }
    }

    float textRunBaseline(const TextLayoutResult &r, const TextLine &line, uint16_t run) {
        if (r.runMetrics.empty()) return line.baseline;

        const TextRunMetrics &m = r.runMetrics[run < r.runMetrics.size() ? run : 0];
        if (m.lineTop) return line.top + m.above;

        if (m.lineBottom) return line.top + line.height - m.below;

        return line.baseline - m.raise;
    }

    LineMetrics textLineMetrics(MeasureGlyphSource *glyphs, const TextStyle &style) {
        return lineMetricsOf(glyphs, textFontHandle(glyphs, style), style);
    }

    float textLineAdvance(const Paint &p, const LineMetrics &m) {
        return resolveLineAdvance(p.lineHeightUnit, p.lineHeightValue, resolvedFontSize(p),
                                  m.ascent + m.descent + m.lineGap);
    }

    float textBaselineInLine(const Paint &p, const LineMetrics &m) {
        const float halfLeading = (textLineAdvance(p, m) - (m.ascent + m.descent)) * 0.5f;

        return halfLeading + m.ascent;
    }
}
