#ifndef CREACT_RENDER_BACKEND_TEXT_RGBA_RESAMPLE_H
#define CREACT_RENDER_BACKEND_TEXT_RGBA_RESAMPLE_H

#include <cstdint>
#include <span>
#include <vector>

namespace creact {
    struct RgbaSize {
        int width = 0;
        int height = 0;
    };

    std::vector<uint8_t> resampleToPremultiplied(std::span<const uint8_t> straight, RgbaSize from, RgbaSize to);
}

#endif
