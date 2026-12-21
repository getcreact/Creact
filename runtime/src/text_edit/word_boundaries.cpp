#include "text_edit/word_boundaries.h"

#include "text_edit/text_boundaries.h"

#include <algorithm>
#include <cstdint>
#include <span>

namespace creact::text_edit {
    namespace {
        constexpr uint32_t kRightSingleQuote = 0x2019;

        enum class CharClass : uint8_t { Space, Word, Punct, Newline };

        struct CodepointRange {
            uint32_t first = 0;
            uint32_t last = 0;
        };

        constexpr CodepointRange kSpaceRanges[] = {
            {' ', ' '},       {'\t', '\t'},     {0x00A0, 0x00A0}, {0x2000, 0x200A},
            {0x202F, 0x202F}, {0x205F, 0x205F}, {0x3000, 0x3000},
        };

        constexpr CodepointRange kAsciiWordRanges[] = {{'0', '9'}, {'A', 'Z'}, {'a', 'z'}, {'_', '_'}};

        constexpr CodepointRange kNonAsciiPunctRanges[] = {
            {0x00A1, 0x00BF}, {0x00D7, 0x00D7}, {0x00F7, 0x00F7}, {0x2010, 0x205E},
            {0x3001, 0x3003}, {0x3008, 0x3011}, {0xFF01, 0xFF0F}, {0xFF1A, 0xFF20},
        };

        bool inRange(uint32_t cp, uint32_t lo, uint32_t hi) {
            return cp >= lo && cp <= hi;
        }

        bool inAnyRange(uint32_t cp, std::span<const CodepointRange> ranges) {
            return std::ranges::any_of(ranges, [cp](CodepointRange r) { return inRange(cp, r.first, r.last); });
        }

        bool isAsciiDigit(uint32_t cp) {
            return inRange(cp, '0', '9');
        }

        CharClass classOf(uint32_t cp) {
            if (cp == '\n' || cp == '\r') return CharClass::Newline;

            if (inAnyRange(cp, kSpaceRanges)) return CharClass::Space;

            if (cp < 0x80) return inAnyRange(cp, kAsciiWordRanges) ? CharClass::Word : CharClass::Punct;

            return inAnyRange(cp, kNonAsciiPunctRanges) ? CharClass::Punct : CharClass::Word;
        }

        bool isLetter(uint32_t cp) {
            return classOf(cp) == CharClass::Word && !isAsciiDigit(cp) && cp != '_';
        }

        bool joinsWordAround(uint32_t before, uint32_t punct, uint32_t after) {
            const bool betweenLetters = isLetter(before) && isLetter(after);
            const bool betweenDigits = isAsciiDigit(before) && isAsciiDigit(after);
            if (punct == '\'' || punct == kRightSingleQuote || punct == '.') return betweenLetters || betweenDigits;

            return (punct == ',' || punct == ';') && betweenDigits;
        }

        bool isInsideWord(std::string_view s, size_t byte) {
            if (byte == 0) return false;

            const size_t after = nextBoundary(s, byte);
            if (after >= s.size()) return false;

            const uint32_t before = codepointAt(s, prevBoundary(s, byte));

            return joinsWordAround(before, codepointAt(s, byte), codepointAt(s, after));
        }

        CharClass classAt(std::string_view s, size_t byte) {
            const CharClass c = classOf(codepointAt(s, byte));

            return c == CharClass::Punct && isInsideWord(s, byte) ? CharClass::Word : c;
        }

        CharClass classBefore(std::string_view s, size_t byte) {
            return classAt(s, prevBoundary(s, byte));
        }

        bool isGap(CharClass c) {
            return c == CharClass::Space || c == CharClass::Newline;
        }

        size_t skipForward(std::string_view s, size_t byte, CharClass c) {
            while (byte < s.size() && classAt(s, byte) == c) byte = nextBoundary(s, byte);

            return byte;
        }

        size_t skipBackward(std::string_view s, size_t byte, CharClass c) {
            while (byte > 0 && classBefore(s, byte) == c) byte = prevBoundary(s, byte);

            return byte;
        }
    }

    size_t nextWordStart(std::string_view s, size_t byte) {
        size_t at = snapToBoundary(s, byte);
        if (at >= s.size()) return s.size();

        const CharClass c = classAt(s, at);
        if (c == CharClass::Newline) return nextBoundary(s, at);

        if (c != CharClass::Space) at = skipForward(s, at, c);

        return skipForward(s, at, CharClass::Space);
    }

    size_t nextWordEnd(std::string_view s, size_t byte) {
        size_t at = snapToBoundary(s, byte);
        while (at < s.size() && classAt(s, at) != CharClass::Word) at = nextBoundary(s, at);

        return skipForward(s, at, CharClass::Word);
    }

    size_t prevWordStart(std::string_view s, size_t byte) {
        size_t at = snapToBoundary(s, byte);
        while (at > 0 && isGap(classBefore(s, at))) at = prevBoundary(s, at);

        return at == 0 ? 0 : skipBackward(s, at, classBefore(s, at));
    }

    ByteRange wordAt(std::string_view s, size_t byte) {
        if (s.empty()) return {};

        size_t at = snapToBoundary(s, byte);
        if (at >= s.size()) at = prevBoundary(s, s.size());

        CharClass c = classAt(s, at);
        if (isGap(c) && at > 0 && classBefore(s, at) == CharClass::Word) {
            at = prevBoundary(s, at);
            c = CharClass::Word;
        }

        if (c == CharClass::Newline) return {at, at};

        if (c == CharClass::Punct) return {at, nextBoundary(s, at)};

        return {skipBackward(s, at, c), skipForward(s, at, c)};
    }
}
