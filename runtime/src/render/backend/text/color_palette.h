#ifndef CREACT_RENDER_BACKEND_TEXT_COLOR_PALETTE_H
#define CREACT_RENDER_BACKEND_TEXT_COLOR_PALETTE_H

#include "render/style/color.h"

#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace creact {
    constexpr uint16_t kForegroundPaletteIndex = 0xFFFF;

    std::vector<Color> firstPalette(std::span<const uint8_t> bytes);

    std::optional<Color> paletteColor(std::span<const Color> palette, uint16_t index);
}

#endif
