#ifndef CREACT_MODULES_SVG_RASTER_THORVG_RASTERIZER_H
#define CREACT_MODULES_SVG_RASTER_THORVG_RASTERIZER_H

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace creact {
    bool svgRasterizerAvailable();

    std::optional<std::vector<uint32_t>> rasterizeSvg(const std::string &markup, uint32_t width, uint32_t height);
}

#endif
