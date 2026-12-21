#include "render/backend/draw/text_decorations.h"

#include <algorithm>
#include <cmath>

namespace creact {
    namespace {
        struct LineBand {
            float x0 = 0.0f;
            float x1 = 0.0f;
            float top = 0.0f;
            float thickness = 0.0f;
        };

        float snap(float v, float pixel) {
            return std::floor(v / pixel + 0.5f) * pixel;
        }

        bool isLength(const DecorationLength &l) {
            return l.kind == DecorationLength::Kind::Px || l.kind == DecorationLength::Kind::Percent;
        }

        float lengthPx(const DecorationLength &l, float fontSize) {
            return l.kind == DecorationLength::Kind::Percent ? fontSize * l.value / 100.0f : l.value;
        }

        float fontSizeOf(const AppliedDecoration &d, const DecorationMetrics &m) {
            return d.fontSize > 0.0f ? d.fontSize : m.fontSize;
        }

        float declaringScale(const AppliedDecoration &d, const DecorationMetrics &m) {
            if (d.fontSize <= 0.0f || m.fontSize <= 0.0f) return 1.0f;

            return d.fontSize / m.fontSize;
        }

        float fontThickness(const AppliedDecoration &d, DecorationLines line, const DecorationMetrics &m) {
            const float t = line == DecorationLines::LineThrough && m.strikeoutThickness > 0.0f ? m.strikeoutThickness
                                                                                                : m.underlineThickness;

            return t > 0.0f ? t * declaringScale(d, m) : fontSizeOf(d, m) / 14.0f;
        }

        float strikeoutLift(const AppliedDecoration &d, const DecorationMetrics &m) {
            if (m.strikeoutPosition > 0.0f) return m.strikeoutPosition * declaringScale(d, m);

            if (m.xHeight > 0.0f) return m.xHeight * 0.5f * declaringScale(d, m);

            return fontSizeOf(d, m) * 0.3f;
        }

        float underlineDrop(const AppliedDecoration &d, const DecorationMetrics &m) {
            if (m.underlinePosition > 0.0f) return m.underlinePosition * declaringScale(d, m);

            return fontSizeOf(d, m) * 0.1f;
        }

        float lineTop(const AppliedDecoration &d, DecorationLines line, const DecorationMetrics &m, float baseline,
                      float t) {
            if (line == DecorationLines::Overline) return baseline - m.ascent * declaringScale(d, m);

            if (line == DecorationLines::LineThrough) return baseline - strikeoutLift(d, m) - t * 0.5f;

            if (isLength(d.underlineOffset)) return baseline + lengthPx(d.underlineOffset, fontSizeOf(d, m));

            return baseline + std::max(underlineDrop(d, m) - t * 0.5f, 0.0f);
        }

        void addRect(std::vector<DecorationRect> &out, float x, float y, float w, float h, float radius = 0.0f) {
            if (w > 0.0f && h > 0.0f) out.push_back(DecorationRect{x, y, w, h, radius});
        }

        void solidLine(std::vector<DecorationRect> &out, const LineBand &band) {
            addRect(out, band.x0, band.top, band.x1 - band.x0, band.thickness);
        }

        void doubleLines(std::vector<DecorationRect> &out, DecorationLines line, LineBand band, float pixel) {
            const float pairStep = std::max(pixel, band.thickness) + band.thickness;
            if (line == DecorationLines::Overline) band.top -= pairStep;
            else if (line == DecorationLines::LineThrough) band.top = snap(band.top - pairStep * 0.5f, pixel);

            solidLine(out, band);
            band.top += pairStep;
            solidLine(out, band);
        }

        int stepsAcross(const LineBand &band, float step) {
            return int(std::ceil((band.x1 - band.x0) / step));
        }

        void dashes(std::vector<DecorationRect> &out, const LineBand &band, float dash, float gap, float radius) {
            const float step = dash + gap;
            const int count = stepsAcross(band, step);
            for (int i = 0; i < count; ++i) {
                const float offset = float(i) * step;
                addRect(out, band.x0 + offset, band.top, std::min(dash, band.x1 - band.x0 - offset), band.thickness,
                        radius);
            }
        }

        float wavyCentre(DecorationLines line, float mid, float amplitude) {
            if (line == DecorationLines::Overline) return mid - amplitude;

            if (line == DecorationLines::LineThrough) return mid;

            return mid + amplitude;
        }

        void wavyLine(std::vector<DecorationRect> &out, DecorationLines line, const LineBand &band, float pixel) {
            const float t = band.thickness;
            const float amplitude = std::max(pixel, snap(t * 1.25f, pixel));
            const float centre = wavyCentre(line, band.top + t * 0.5f, amplitude);
            const float reach = amplitude + t * 0.5f;
            DecorationRect rect{band.x0, centre - reach, band.x1 - band.x0, 2.0f * reach};
            rect.wave = WaveLine{amplitude, std::max(4.0f * pixel, t * 6.0f), t};
            out.push_back(rect);
        }
    }

    float decorationThickness(const AppliedDecoration &d, DecorationLines line, const DecorationMetrics &m,
                              float pixel) {
        const float t = isLength(d.thickness) ? lengthPx(d.thickness, fontSizeOf(d, m)) : fontThickness(d, line, m);

        return std::max(pixel, snap(t, pixel));
    }

    void decorationRects(const AppliedDecoration &d, DecorationLines line, const DecorationMetrics &m, float x0,
                         float x1, float baseline, float pixel, std::vector<DecorationRect> &out) {
        if (!(x1 > x0) || pixel <= 0.0f) return;

        const float t = decorationThickness(d, line, m, pixel);
        const LineBand band{x0, x1, snap(lineTop(d, line, m, baseline, t), pixel), t};
        switch (d.style) {
            case DecorationStyle::Solid: solidLine(out, band); break;
            case DecorationStyle::Double: doubleLines(out, line, band, pixel); break;
            case DecorationStyle::Dotted: dashes(out, band, t, t, t * 0.5f); break;
            case DecorationStyle::Dashed:
                dashes(out, band, std::max(2.0f * pixel, t * 3.0f), std::max(pixel, t * 2.0f), 0.0f);
                break;
            case DecorationStyle::Wavy: wavyLine(out, line, band, pixel); break;
        }
    }
}
