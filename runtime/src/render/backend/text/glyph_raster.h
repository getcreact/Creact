#ifndef CREACT_RENDER_BACKEND_TEXT_GLYPH_RASTER_H
#define CREACT_RENDER_BACKEND_TEXT_GLYPH_RASTER_H

#include "render/font_weight.h"

#include <stb_truetype.h>

#include <cstdint>
#include <vector>

namespace creact::glyphraster {
    constexpr int kSynthBoldWeight = kFontWeightSemiBold;
    constexpr float kSynthObliqueSkew = 0.25f;

    struct Box {
        int x0 = 0, y0 = 0, x1 = 0, y1 = 0;

        int w() const { return x1 - x0; }

        int h() const { return y1 - y0; }
    };

    struct Pen {
        const stbtt_fontinfo *info = nullptr;
        int glyphIndex = 0;
        float scale = 0.0f;
        float shiftX = 0.0f;
        float outset = 0.0f;
        float skew = 0.0f;
    };

    bool isHeavy(int weight);

    float synthBoldOutset(float pixelSize, bool synth);

    float phaseShift(int phase);

    Box glyphBox(const Pen &pen);

    void rasterize(const Pen &pen, const Box &box, uint8_t *dst, int dstStride, std::vector<uint8_t> &scratch);
}

#endif
