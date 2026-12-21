#ifndef CREACT_LAYOUT_LAYOUT_CONTEXT_H
#define CREACT_LAYOUT_LAYOUT_CONTEXT_H

#include "layout/layout_features.h"
#include "layout/yoga/layout_size.h"

#include <yoga/Yoga.h>

namespace creact {
    class MeasureGlyphSource;

    struct LayoutContext {
        MeasureGlyphSource *measureGlyphs = nullptr;
        LayoutSize viewport;
        LayoutFeatures features;
    };

    inline const LayoutContext *layoutContextOf(YGNodeRef yoga) {
        if (!yoga) return nullptr;

        return static_cast<const LayoutContext *>(YGConfigGetContext(YGNodeGetConfig(yoga)));
    }
}

#endif
