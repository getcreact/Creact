#ifndef CREACT_LAYOUT_PAINT_PAINT_BITS_H
#define CREACT_LAYOUT_PAINT_PAINT_BITS_H

#include "core/flags.h"

#include <cstdint>

namespace creact {
    enum class PaintBits : uint32_t {
        None = 0,
        TextColor = 1u << 0,
        FontFamily = 1u << 1,
        FontSize = 1u << 2,
        FontWeight = 1u << 3,
        LetterSpacing = 1u << 4,
        WhiteSpace = 1u << 5,
        TextTransform = 1u << 6,
        TextAlign = 1u << 7,
        LineHeight = 1u << 8,
        TextShadow = 1u << 9,
    };

    template<>
    inline constexpr bool kIsFlagSet<PaintBits> = true;
}

#endif
