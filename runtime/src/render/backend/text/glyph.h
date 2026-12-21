#ifndef CREACT_RENDER_BACKEND_TEXT_GLYPH_H
#define CREACT_RENDER_BACKEND_TEXT_GLYPH_H

#include "render/text_metrics.h"

namespace creact {
    constexpr int kSubpixelPhases = 4;

    struct Glyph : GlyphMetrics {
        float u0 = 0, v0 = 0, u1 = 0, v1 = 0;
        bool layered = false;
        bool color = false;
    };
}

#endif
