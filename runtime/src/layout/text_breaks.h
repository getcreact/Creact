#ifndef CREACT_LAYOUT_TEXT_BREAKS_H
#define CREACT_LAYOUT_TEXT_BREAKS_H

#include "render/text_layout_cache.h"

#include <cstdint>
#include <vector>

namespace creact {
    CharFlags classifyTextChar(uint32_t cp, const TextStyle &s);

    void markBreakOpportunities(std::vector<TextChar> &chars, const TextStyle &s);
}

#endif
