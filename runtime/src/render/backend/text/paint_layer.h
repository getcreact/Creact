#ifndef CREACT_RENDER_BACKEND_TEXT_PAINT_LAYER_H
#define CREACT_RENDER_BACKEND_TEXT_PAINT_LAYER_H

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace creact {
    struct LayerPixel {
        float r = 0.0f, g = 0.0f, b = 0.0f, a = 0.0f;
    };

    struct PaintLayer {
        int width = 0;
        int height = 0;
        std::vector<LayerPixel> pixels;

        static PaintLayer cleared(int width, int height);

        LayerPixel &at(int x, int y) { return pixels[size_t(y) * size_t(width) + size_t(x)]; }

        void fill(const LayerPixel &color);

        void mask(std::span<const float> coverage);

        std::vector<uint8_t> rgba8() const;
    };
}

#endif
