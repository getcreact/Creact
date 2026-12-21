#ifndef CREACT_LAYOUT_TEXT_CHAR_ADVANCES_H
#define CREACT_LAYOUT_TEXT_CHAR_ADVANCES_H

#include "layout/text_run_metrics.h"
#include "render/text_layout_cache.h"

#include <vector>

namespace creact {
    void measureTextChars(const TextStyle &s, const std::vector<RunFont> &fonts,
                          const std::vector<TextRunSegment> &runEnds, TextLayoutResult &out);
}

#endif
