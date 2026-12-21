#include "render/backend/text/color_glyphs.h"

#include "render/backend/text/color_palette.h"
#include "render/backend/text/font_tables.h"
#include "render/backend/text/font_table_view.h"

#include <algorithm>

namespace creact {
    namespace {
        constexpr size_t kBaseRecordSize = 6;
        constexpr size_t kLayerRecordSize = 4;
    }

    ColorGlyphs ColorGlyphs::parse(std::span<const uint8_t> font, int faceIndex) {
        const FontTableView colr{fontTableBytes(font, faceIndex, "COLR")};
        const std::vector<Color> palette = firstPalette(fontTableBytes(font, faceIndex, "CPAL"));
        const size_t baseCount = colr.u16(2);
        const size_t bases = colr.u32(4);
        const size_t layers = colr.u32(8);
        const size_t layerCount = colr.u16(12);
        ColorGlyphs out;
        if (palette.empty() || !colr.has(bases, baseCount * kBaseRecordSize) ||
            !colr.has(layers, layerCount * kLayerRecordSize)) {
            return out;
        }

        out.layers_.reserve(layerCount);
        for (size_t i = 0; i < layerCount; ++i) {
            const size_t at = layers + i * kLayerRecordSize;
            out.layers_.push_back(ColorLayer{colr.u16(at), paletteColor(palette, colr.u16(at + 2))});
        }

        for (size_t i = 0; i < baseCount; ++i) {
            const size_t at = bases + i * kBaseRecordSize;
            const BaseGlyph base{colr.u16(at), colr.u16(at + 2), colr.u16(at + 4)};
            if (base.layerCount > 0 && base.firstLayer + base.layerCount <= layerCount) out.bases_.push_back(base);
        }

        std::ranges::sort(out.bases_, {}, &BaseGlyph::glyph);

        return out;
    }

    std::span<const ColorLayer> ColorGlyphs::layersOf(int glyph) const {
        const auto base = std::ranges::lower_bound(bases_, glyph, {}, [](const BaseGlyph &b) { return int(b.glyph); });
        if (base == bases_.end() || base->glyph != glyph) return {};

        return std::span(layers_).subspan(base->firstLayer, base->layerCount);
    }
}
