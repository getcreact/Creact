#ifndef CREACT_RENDER_BACKEND_TEXT_COVERAGE_RASTER_H
#define CREACT_RENDER_BACKEND_TEXT_COVERAGE_RASTER_H

#include "render/affine.h"

#include <span>
#include <vector>

namespace creact {
    using Polyline = std::vector<Point2D>;

    std::vector<float> rasterizeCoverage(std::span<const Polyline> contours, int width, int height);
}

#endif
