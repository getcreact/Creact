#ifndef CREACT_CORE_GRAPHEME_H
#define CREACT_CORE_GRAPHEME_H

#include <cstdint>

namespace creact {
    struct GraphemeTail {
        uint32_t last = 0;
        int regionalIndicators = 0;
    };

    bool isGraphemeExtend(uint32_t cp);

    bool isRegionalIndicator(uint32_t cp);

    bool continuesGrapheme(GraphemeTail tail, uint32_t cp);

    GraphemeTail extendGrapheme(GraphemeTail tail, uint32_t cp);
}

#endif
