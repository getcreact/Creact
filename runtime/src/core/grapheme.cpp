#include "core/grapheme.h"

#include <algorithm>
#include <iterator>

namespace creact {
    namespace {
        constexpr uint32_t kZeroWidthJoiner = 0x200D;
        constexpr uint32_t kFirstExtend = 0x0300;
        constexpr uint32_t kDelete = 0x7F;

        struct CodepointRange {
            uint32_t first = 0;
            uint32_t last = 0;
        };

        constexpr CodepointRange kExtendRanges[] = {
            {0x0300, 0x036F},   {0x0483, 0x0489},   {0x0591, 0x05BD},   {0x05BF, 0x05BF}, {0x05C1, 0x05C2},
            {0x05C4, 0x05C5},   {0x05C7, 0x05C7},   {0x0610, 0x061A},   {0x064B, 0x065F}, {0x0670, 0x0670},
            {0x06D6, 0x06DC},   {0x06DF, 0x06E4},   {0x06E7, 0x06E8},   {0x06EA, 0x06ED}, {0x0900, 0x0903},
            {0x093A, 0x093C},   {0x093E, 0x094F},   {0x0951, 0x0957},   {0x0962, 0x0963}, {0x0E31, 0x0E31},
            {0x0E34, 0x0E3A},   {0x0E47, 0x0E4E},   {0x1AB0, 0x1AFF},   {0x1DC0, 0x1DFF}, {0x200C, 0x200D},
            {0x20D0, 0x20FF},   {0x302A, 0x302F},   {0x3099, 0x309A},   {0xFE00, 0xFE0F}, {0xFE20, 0xFE2F},
            {0x1F3FB, 0x1F3FF}, {0xE0020, 0xE007F}, {0xE0100, 0xE01EF},
        };

        bool isControl(uint32_t cp) {
            return cp < 0x20 || (cp >= kDelete && cp <= 0x9F) || cp == 0x2028 || cp == 0x2029;
        }

        bool joinsCarriageReturn(uint32_t prev, uint32_t cp) {
            return prev == '\r' && cp == '\n';
        }

        bool completesFlag(GraphemeTail tail, uint32_t cp) {
            return tail.regionalIndicators % 2 == 1 && isRegionalIndicator(cp);
        }
    }

    bool isGraphemeExtend(uint32_t cp) {
        if (cp < kFirstExtend) return false;

        const auto range = std::ranges::lower_bound(kExtendRanges, cp, {}, &CodepointRange::last);

        return range != std::end(kExtendRanges) && range->first <= cp;
    }

    bool isRegionalIndicator(uint32_t cp) {
        return cp >= 0x1F1E6 && cp <= 0x1F1FF;
    }

    bool continuesGrapheme(GraphemeTail tail, uint32_t cp) {
        if (joinsCarriageReturn(tail.last, cp)) return true;

        if (isControl(tail.last) || isControl(cp)) return false;

        return isGraphemeExtend(cp) || tail.last == kZeroWidthJoiner || completesFlag(tail, cp);
    }

    GraphemeTail extendGrapheme(GraphemeTail tail, uint32_t cp) {
        return GraphemeTail{cp, isRegionalIndicator(cp) ? tail.regionalIndicators + 1 : 0};
    }
}
