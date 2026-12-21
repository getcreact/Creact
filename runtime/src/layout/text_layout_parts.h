#ifndef CREACT_LAYOUT_TEXT_LAYOUT_PARTS_H
#define CREACT_LAYOUT_TEXT_LAYOUT_PARTS_H

#include "render/text_layout_cache.h"

#include <cstdint>
#include <vector>

namespace creact::text_parts {
    constexpr uint32_t kLineSeparator = 0x2028;

    inline bool preservesSpaces(WhiteSpaceMode m) {
        return m == WhiteSpaceMode::Pre || m == WhiteSpaceMode::PreWrap || m == WhiteSpaceMode::BreakSpaces;
    }

    inline void extendSegments(std::vector<TextRunSegment> &segments, uint32_t end, uint16_t run) {
        if (!segments.empty() && segments.back().run == run) segments.back().end = end;
        else segments.push_back(TextRunSegment{end, run});
    }
}

#endif
