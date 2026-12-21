#ifndef CREACT_LAYOUT_TEXT_LINE_BREAKING_H
#define CREACT_LAYOUT_TEXT_LINE_BREAKING_H

#include "render/text_layout_cache.h"

namespace creact {
    bool whiteSpaceWraps(WhiteSpaceMode m);

    void breakTextLines(TextLayoutResult &r, const TextStyle &s, float maxWidth);
}

#endif
