#ifndef CREACT_RENDER_BACKEND_DRAW_TEXT_DECORATIONS_H
#define CREACT_RENDER_BACKEND_DRAW_TEXT_DECORATIONS_H

#include "render/backend/draw/draw_types.h"
#include "render/text_params.h"

#include <vector>

namespace creact {
    struct DecorationMetrics {
        float fontSize = 16.0f;
        float ascent = 0.0f;
        float underlinePosition = 0.0f;
        float underlineThickness = 0.0f;
        float strikeoutPosition = 0.0f;
        float strikeoutThickness = 0.0f;
        float xHeight = 0.0f;
    };

    struct DecorationRect {
        float x = 0.0f, y = 0.0f, w = 0.0f, h = 0.0f;
        float radius = 0.0f;
        WaveLine wave;

        bool wavy() const { return wave.wavelength > 0.0f; }
    };

    float decorationThickness(const AppliedDecoration &d, DecorationLines line, const DecorationMetrics &m,
                              float pixel);

    void decorationRects(const AppliedDecoration &d, DecorationLines line, const DecorationMetrics &m, float x0,
                         float x1, float baseline, float pixel, std::vector<DecorationRect> &out);
}

#endif
