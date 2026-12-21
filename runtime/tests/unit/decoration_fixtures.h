#ifndef CREACT_TESTS_UNIT_DECORATION_FIXTURES_H
#define CREACT_TESTS_UNIT_DECORATION_FIXTURES_H

#include "render/backend/draw/text_decorations.h"

#include <cstdint>
#include <vector>

namespace creact::test {
    inline creact::DecorationMetrics fontMetrics() {
        creact::DecorationMetrics m;
        m.fontSize = 20.0f;
        m.ascent = 16.0f;
        m.underlinePosition = 2.0f;
        m.underlineThickness = 1.0f;
        m.strikeoutPosition = 6.0f;
        m.strikeoutThickness = 2.0f;

        return m;
    }

    inline creact::DecorationMetrics emptyMetrics(float fontSize) {
        creact::DecorationMetrics m;
        m.fontSize = fontSize;

        return m;
    }

    inline creact::AppliedDecoration styled(creact::DecorationStyle style) {
        creact::AppliedDecoration d;
        d.style = style;

        return d;
    }

    inline std::vector<creact::DecorationRect> rectsOf(const creact::AppliedDecoration &d, creact::DecorationLines line,
                                                       const creact::DecorationMetrics &m, float x0 = 0.0f,
                                                       float x1 = 100.0f, float pixel = 1.0f) {
        std::vector<creact::DecorationRect> out;
        creact::decorationRects(d, line, m, x0, x1, 50.0f, pixel, out);

        return out;
    }
}

#endif
