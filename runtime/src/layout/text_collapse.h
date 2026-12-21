#ifndef CREACT_LAYOUT_TEXT_COLLAPSE_H
#define CREACT_LAYOUT_TEXT_COLLAPSE_H

#include "render/text_layout_cache.h"

#include <string>
#include <vector>

namespace creact {
    std::string collapseWhiteSpace(const std::string &text, WhiteSpaceMode mode);

    std::string transformText(std::string text, TextTransformMode mode);

    void displayWithRuns(const std::string &text, const TextStyle &s, std::string &display,
                         std::vector<TextRunSegment> &runEnds);
}

#endif
