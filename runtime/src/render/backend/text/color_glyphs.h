#ifndef CREACT_RENDER_BACKEND_TEXT_COLOR_GLYPHS_H
#define CREACT_RENDER_BACKEND_TEXT_COLOR_GLYPHS_H

#include "render/style/color.h"

#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace creact {
    struct ColorLayer {
        uint16_t glyph = 0;
        std::optional<Color> color;
    };

    class ColorGlyphs {
    public:
        static ColorGlyphs parse(std::span<const uint8_t> font, int faceIndex);

        std::span<const ColorLayer> layersOf(int glyph) const;

        bool empty() const { return bases_.empty(); }

    private:
        struct BaseGlyph {
            uint16_t glyph = 0;
            uint32_t firstLayer = 0;
            uint32_t layerCount = 0;
        };

        std::vector<BaseGlyph> bases_;
        std::vector<ColorLayer> layers_;
    };
}

#endif
