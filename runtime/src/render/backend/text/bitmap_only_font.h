#ifndef CREACT_RENDER_BACKEND_TEXT_BITMAP_ONLY_FONT_H
#define CREACT_RENDER_BACKEND_TEXT_BITMAP_ONLY_FONT_H

#include <stb_truetype.h>

#include <cstdint>
#include <span>

namespace creact {
    bool initBitmapOnlyFont(stbtt_fontinfo &info, std::span<const uint8_t> font, int faceIndex);
}

#endif
