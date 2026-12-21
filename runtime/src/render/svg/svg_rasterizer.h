#ifndef CREACT_RENDER_SVG_SVG_RASTERIZER_H
#define CREACT_RENDER_SVG_SVG_RASTERIZER_H

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace creact {
    constexpr uint32_t kMaxSvgRasterSide = 4096;

    using SvgRasterizer = std::optional<std::vector<uint32_t>> (*)(const std::string &markup, uint32_t width,
                                                                   uint32_t height);
}

#endif
