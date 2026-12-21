#ifndef CREACT_RENDER_BACKEND_TEXT_GLYPH_OUTLINE_H
#define CREACT_RENDER_BACKEND_TEXT_GLYPH_OUTLINE_H

#include "render/affine.h"
#include "render/backend/text/coverage_raster.h"

#include <stb_truetype.h>

#include <optional>
#include <span>
#include <vector>

namespace creact {
    std::vector<Polyline> glyphOutline(const stbtt_fontinfo &info, int glyph, const Affine2D &transform);

    std::optional<AffineBounds> outlineBounds(std::span<const Polyline> contours);
}

#endif
