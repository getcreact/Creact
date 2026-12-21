#ifndef CREACT_RENDER_BACKEND_TEXT_COMPOSITE_MODES_H
#define CREACT_RENDER_BACKEND_TEXT_COMPOSITE_MODES_H

#include "render/backend/text/paint_layer.h"

#include <cstdint>

namespace creact {
    enum class CompositeMode : uint8_t {
        Clear,
        Src,
        Dest,
        SrcOver,
        DestOver,
        SrcIn,
        DestIn,
        SrcOut,
        DestOut,
        SrcAtop,
        DestAtop,
        Xor,
        Plus,
        Screen,
        Overlay,
        Darken,
        Lighten,
        ColorDodge,
        ColorBurn,
        HardLight,
        SoftLight,
        Difference,
        Exclusion,
        Multiply,
        Hue,
        Saturation,
        Color,
        Luminosity,
    };

    constexpr uint8_t kCompositeModeCount = uint8_t(CompositeMode::Luminosity) + 1;

    LayerPixel composite(const LayerPixel &source, const LayerPixel &backdrop, CompositeMode mode);

    void compositeOnto(PaintLayer &backdrop, const PaintLayer &source, CompositeMode mode);
}

#endif
