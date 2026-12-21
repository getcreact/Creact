#ifndef CREACT_RENDER_BACKEND_TEXT_COLR_PAINT_H
#define CREACT_RENDER_BACKEND_TEXT_COLR_PAINT_H

#include "render/affine.h"
#include "render/backend/text/color_line.h"
#include "render/backend/text/colr_tables.h"
#include "render/backend/text/composite_modes.h"
#include "render/backend/text/paint_gradients.h"
#include "render/backend/text/paint_layer.h"

#include <cstddef>
#include <cstdint>

namespace creact {
    enum class PaintKind : uint8_t {
        Invalid,
        Layers,
        Solid,
        Gradient,
        Glyph,
        ColrGlyph,
        Transform,
        Composite,
    };

    struct PaintNode {
        PaintKind kind = PaintKind::Invalid;
        size_t child = 0;
        size_t backdrop = 0;
        uint32_t firstLayer = 0;
        uint32_t layerCount = 0;
        uint16_t glyph = 0;
        CompositeMode mode = CompositeMode::SrcOver;
        LayerPixel color;
        Affine2D transform;
        GradientGeometry geometry;
        ColorLine colors;
    };

    PaintNode readPaint(const ColrTables &tables, size_t offset);
}

#endif
