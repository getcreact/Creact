#include "render/backend/text/bitmap_strike.h"

namespace creact {
    namespace {
        bool closerAbove(const StrikeSize &candidate, const std::optional<StrikeSize> &best) {
            return !best || candidate.ppem < best->ppem;
        }

        bool closerBelow(const StrikeSize &candidate, const std::optional<StrikeSize> &best) {
            return !best || candidate.ppem > best->ppem;
        }
    }

    std::optional<size_t> closestStrike(std::span<const StrikeSize> sizes, float pixelSize) {
        std::optional<StrikeSize> above;
        std::optional<StrikeSize> below;
        for (const StrikeSize &size: sizes) {
            if (size.ppem <= 0) continue;

            if (float(size.ppem) >= pixelSize) {
                if (closerAbove(size, above)) above = size;
            } else if (closerBelow(size, below)) {
                below = size;
            }
        }

        if (above) return above->strike;

        return below ? std::optional(below->strike) : std::nullopt;
    }
}
