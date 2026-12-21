#include "render/backend/text/paint_layer.h"

#include <algorithm>
#include <cmath>

namespace creact {
    namespace {
        uint8_t byteOf(float value) {
            return uint8_t(std::lround(std::clamp(value, 0.0f, 1.0f) * 255.0f));
        }
    }

    PaintLayer PaintLayer::cleared(int width, int height) {
        return PaintLayer{width, height, std::vector<LayerPixel>(size_t(width) * size_t(height))};
    }

    void PaintLayer::fill(const LayerPixel &color) {
        std::ranges::fill(pixels, color);
    }

    void PaintLayer::mask(std::span<const float> coverage) {
        for (size_t i = 0; i < pixels.size() && i < coverage.size(); ++i) {
            LayerPixel &p = pixels[i];
            const float c = coverage[i];
            p = LayerPixel{p.r * c, p.g * c, p.b * c, p.a * c};
        }
    }

    std::vector<uint8_t> PaintLayer::rgba8() const {
        std::vector<uint8_t> out;
        out.reserve(pixels.size() * 4);
        for (const LayerPixel &p: pixels) {
            const float a = std::clamp(p.a, 0.0f, 1.0f);
            out.push_back(byteOf(std::min(p.r, a)));
            out.push_back(byteOf(std::min(p.g, a)));
            out.push_back(byteOf(std::min(p.b, a)));
            out.push_back(byteOf(a));
        }

        return out;
    }
}
