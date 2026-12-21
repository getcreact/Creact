#ifndef CREACT_LAYOUT_TEXT_METRICS_H
#define CREACT_LAYOUT_TEXT_METRICS_H

#include "render/measure_glyph_source.h"
#include "render/primitive_node.h"

namespace creact {
    MeasureGlyphSource *measureGlyphsOf(const PrimitiveNode &n);

    inline float resolveLineAdvance(LineHeightUnit unit, float lineHeight, float fontSize, float metricLineHeight) {
        switch (unit) {
            case LineHeightUnit::Multiplier: return fontSize * lineHeight;
            case LineHeightUnit::Px: return lineHeight;
            default: return metricLineHeight;
        }
    }
}

#endif
