#include "layout/text_metrics.h"

#include "layout/layout_context.h"

namespace creact {
    MeasureGlyphSource *measureGlyphsOf(const PrimitiveNode &n) {
        const LayoutContext *context = layoutContextOf(n.yoga);

        return context ? context->measureGlyphs : nullptr;
    }
}
