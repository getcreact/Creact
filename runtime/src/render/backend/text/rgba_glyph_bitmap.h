#ifndef CREACT_RENDER_BACKEND_TEXT_RGBA_GLYPH_BITMAP_H
#define CREACT_RENDER_BACKEND_TEXT_RGBA_GLYPH_BITMAP_H

#include <cstdint>
#include <vector>

namespace creact {
    struct RgbaGlyphBitmap {
        int left = 0;
        int top = 0;
        int width = 0;
        int height = 0;
        std::vector<uint8_t> pixels;
    };
}

#endif
