#ifndef CREACT_RENDER_TEXT_METRICS_H
#define CREACT_RENDER_TEXT_METRICS_H

#include <cstdint>

namespace creact {
    enum class FontSlant : uint8_t { Normal = 0, Italic = 1, Oblique = 2 };

    struct GlyphMetrics {
        bool valid = false;
        int w = 0, h = 0;
        int bearingX = 0, bearingY = 0;
        float advance = 0;

        bool hasInk() const { return w > 0 && h > 0; }
    };

    struct GlyphAdvance {
        bool valid = false;
        float advance = 0;
        float kerning = 0;
    };

    struct LineMetrics {
        float ascent = 0;
        float descent = 0;
        float lineGap = 0;
        float underlinePosition = 0;
        float underlineThickness = 0;
        float strikeoutPosition = 0;
        float strikeoutThickness = 0;
        float xHeight = 0;
        float capHeight = 0;
    };
}

#endif
