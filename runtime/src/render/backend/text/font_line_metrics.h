#ifndef CREACT_RENDER_BACKEND_TEXT_FONT_LINE_METRICS_H
#define CREACT_RENDER_BACKEND_TEXT_FONT_LINE_METRICS_H

#include "render/text_metrics.h"

namespace creact {
    struct FontFace;

    LineMetrics fontLineMetrics(const FontFace *face, float size);
}

#endif
