#include "render/backend/text/font_line_metrics.h"

#include "render/backend/text/font_face.h"

#include <algorithm>
#include <cmath>

namespace creact {
    namespace {
        struct VerticalMetrics {
            int ascent = 0;
            int descent = 0;
            int lineGap = 0;
        };

        float scaled(int units, float scale) {
            return float(units) * scale;
        }

        float glyphTop(const FontFace &face, uint32_t cp, float scale) {
            int x0 = 0, y0 = 0, x1 = 0, y1 = 0;
            if (stbtt_FindGlyphIndex(&face.info, int(cp)) == 0 ||
                !stbtt_GetCodepointBox(&face.info, int(cp), &x0, &y0, &x1, &y1)) {
                return 0.0f;
            }

            return std::max(0.0f, scaled(y1, scale));
        }

        VerticalMetrics verticalMetrics(const FontFace &face) {
            const FontTableInfo &t = face.tables;
            if (t.useTypoMetrics() && t.typoAscender - t.typoDescender > 0) {
                return {t.typoAscender, t.typoDescender, t.typoLineGap};
            }

            VerticalMetrics hhea;
            stbtt_GetFontVMetrics(&face.info, &hhea.ascent, &hhea.descent, &hhea.lineGap);
            if (hhea.ascent == 0 && hhea.descent == 0 && t.winAscent + t.winDescent > 0) {
                return {t.winAscent, -t.winDescent, 0};
            }

            return hhea;
        }

        void applyUnderline(const FontTableInfo &t, float scale, LineMetrics &out) {
            if (!t.hasPost || t.underlineThickness <= 0) return;

            out.underlineThickness = scaled(t.underlineThickness, scale);
            out.underlinePosition = std::max(scaled(-t.underlinePosition, scale) + 0.5f * out.underlineThickness,
                                             0.5f * out.underlineThickness);
        }

        void applyStrikeout(const FontTableInfo &t, float scale, LineMetrics &out) {
            if (t.strikeoutSize <= 0 || t.strikeoutPosition <= 0) return;

            out.strikeoutThickness = scaled(t.strikeoutSize, scale);
            out.strikeoutPosition = std::max(scaled(t.strikeoutPosition, scale) - 0.5f * out.strikeoutThickness, 0.0f);
        }
    }

    LineMetrics fontLineMetrics(const FontFace *face, float size) {
        LineMetrics out;
        if (!face) return out;

        const FontTableInfo &t = face->tables;
        const float scale = stbtt_ScaleForMappingEmToPixels(&face->info, size);
        const VerticalMetrics vertical = verticalMetrics(*face);
        out.ascent = scaled(vertical.ascent, scale);
        out.descent = std::abs(scaled(vertical.descent, scale));
        out.lineGap = scaled(vertical.lineGap, scale);
        applyUnderline(t, scale, out);
        applyStrikeout(t, scale, out);
        out.xHeight = t.xHeight > 0 ? scaled(t.xHeight, scale) : glyphTop(*face, U'x', scale);
        out.capHeight = t.capHeight > 0 ? scaled(t.capHeight, scale) : glyphTop(*face, U'H', scale);

        return out;
    }
}
