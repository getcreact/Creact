#ifndef CREACT_TESTS_UNIT_MEASURE_SCOPE_H
#define CREACT_TESTS_UNIT_MEASURE_SCOPE_H

#include "text_draw_fixtures.h"

#include "layout/layout.h"

namespace creact::test {
    struct MeasureScope {
        creact::Layout &layout;
        HalfEmGlyphs glyphs;

        explicit MeasureScope(creact::Layout &target) : layout(target) { layout.setMeasureGlyphSource(&glyphs); }

        ~MeasureScope() { layout.setMeasureGlyphSource(nullptr); }

        MeasureScope(const MeasureScope &) = delete;

        MeasureScope &operator=(const MeasureScope &) = delete;
    };
}

#endif
