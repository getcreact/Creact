#ifndef CREACT_RENDER_BACKEND_TEXT_COLR_PAINT_TRANSFORM_H
#define CREACT_RENDER_BACKEND_TEXT_COLR_PAINT_TRANSFORM_H

#include "render/affine.h"
#include "render/backend/text/colr_paint_reader.h"

#include <optional>

namespace creact {
    std::optional<Affine2D> paintTransformOf(const PaintReader &p);
}

#endif
