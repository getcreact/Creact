#ifndef CREACT_RENDER_BACKEND_TEXT_BITMAP_STRIKE_H
#define CREACT_RENDER_BACKEND_TEXT_BITMAP_STRIKE_H

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace creact {
    struct BitmapGlyph {
        std::span<const uint8_t> image;
        int ppem = 0;
        int left = 0;
        int bottom = 0;
        int width = 0;
        int height = 0;
    };

    struct StrikeSize {
        size_t strike = 0;
        int ppem = 0;
    };

    std::optional<size_t> closestStrike(std::span<const StrikeSize> sizes, float pixelSize);

    template<typename GlyphInStrike>
    std::optional<BitmapGlyph> closestStrikeGlyph(size_t strikeCount, float pixelSize, const GlyphInStrike &glyphIn) {
        std::vector<StrikeSize> sizes;
        for (size_t strike = 0; strike < strikeCount; ++strike) {
            if (const std::optional<BitmapGlyph> found = glyphIn(strike)) {
                sizes.push_back(StrikeSize{strike, found->ppem});
            }
        }

        const std::optional<size_t> best = closestStrike(sizes, pixelSize);

        return best ? glyphIn(*best) : std::nullopt;
    }
}

#endif
