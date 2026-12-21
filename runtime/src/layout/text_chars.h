#ifndef CREACT_LAYOUT_TEXT_CHARS_H
#define CREACT_LAYOUT_TEXT_CHARS_H

#include "core/utf8.h"

#include <cstdint>
#include <string_view>

namespace creact::text_chars {
    bool isIgnorable(uint32_t cp);

    bool isIdeographic(uint32_t cp);

    bool noBreakBefore(uint32_t cp);

    bool noBreakAfter(uint32_t cp);

    bool isGlue(uint32_t cp);

    bool isOtherBreakableSpace(uint32_t cp);

    bool isWordSeparator(uint32_t cp);

    bool isBreakAfterDash(uint32_t cp);

    bool isAsciiDigit(uint32_t cp);

    bool isLetter(uint32_t cp);

    template<class F>
    void forEachCodepoint(std::string_view text, F &&f) {
        const char *base = text.data();
        const char *p = base;
        const char *end = base + text.size();
        while (p < end) {
            const uint32_t at = uint32_t(p - base);
            f(decodeUtf8(p, end), at);
        }
    }
}

#endif
