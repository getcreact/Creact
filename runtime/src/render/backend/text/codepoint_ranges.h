#ifndef CREACT_RENDER_BACKEND_TEXT_CODEPOINT_RANGES_H
#define CREACT_RENDER_BACKEND_TEXT_CODEPOINT_RANGES_H

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <span>

namespace creact {
    struct CodepointRange {
        uint32_t first;
        uint32_t last;
    };

    inline bool inSortedRanges(std::span<const CodepointRange> ranges, uint32_t cp) {
        const auto after = std::ranges::upper_bound(ranges, cp, {}, &CodepointRange::first);

        return after != ranges.begin() && cp <= std::prev(after)->last;
    }
}

#endif
