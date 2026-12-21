#include <doctest/doctest.h>

#include "layout/text_chars.h"

#include <cstdint>
#include <string_view>
#include <utility>
#include <vector>

namespace creact::test {
    using namespace creact::text_chars;

    namespace {
        std::vector<std::pair<uint32_t, uint32_t>> codepointsWithOffsets(std::string_view text) {
            std::vector<std::pair<uint32_t, uint32_t>> out;
            forEachCodepoint(text, [&out](uint32_t cp, uint32_t at) { out.emplace_back(cp, at); });

            return out;
        }
    }

    TEST_CASE("text chars: zero width and formatting characters are ignorable") {
        for (const uint32_t cp: {0x00ADu, 0x200Bu, 0x200Du, 0x2060u, 0xFEFFu, 0xFE0Fu, 0xE0041u})
            CHECK(isIgnorable(cp));

        for (const uint32_t cp: {uint32_t('a'), uint32_t(' '), 0x00A0u, 0x3000u}) CHECK_FALSE(isIgnorable(cp));
    }

    TEST_CASE("text chars: CJK, kana, hangul and emoji are ideographic unless they are kinsoku punctuation") {
        for (const uint32_t cp: {0x4E00u, 0x3042u, 0x30A2u, 0xAC00u, 0xFF21u, 0x1F600u, 0x20000u}) {
            CHECK(isIdeographic(cp));
        }

        for (const uint32_t cp: {uint32_t('A'), 0x00E9u, 0x3001u, 0x3063u, 0x30FCu, 0x300Cu, 0x300Du, 0xFF08u}) {
            CHECK_FALSE(isIdeographic(cp));
        }
    }

    TEST_CASE("text chars: closing punctuation, small kana and hyphens cannot start a line") {
        for (const uint32_t cp:
             {uint32_t(')'), uint32_t(','), uint32_t('!'), uint32_t('%'), uint32_t('-'), 0x2010u, 0x2013u, 0x201Du,
              0x2026u, 0x3002u, 0x300Du, 0x3063u, 0x30FCu, 0xFF09u}) {
            CHECK(noBreakBefore(cp));
        }

        for (const uint32_t cp: {uint32_t('('), uint32_t('a'), 0x2014u, 0x300Cu, 0x4E00u})
            CHECK_FALSE(noBreakBefore(cp));
    }

    TEST_CASE("text chars: opening punctuation and currency signs cannot end a line") {
        for (const uint32_t cp: {uint32_t('('), uint32_t('$'), 0x00BFu, 0x201Cu, 0x201Eu, 0x20ACu, 0x300Cu, 0xFF08u}) {
            CHECK(noBreakAfter(cp));
        }

        for (const uint32_t cp: {uint32_t(')'), uint32_t('a'), uint32_t('-'), 0x300Du}) CHECK_FALSE(noBreakAfter(cp));
    }

    TEST_CASE("text chars: no-break spaces, the non-breaking hyphen and the word joiner glue") {
        for (const uint32_t cp: {0x00A0u, 0x202Fu, 0x2007u, 0x2011u, 0x2060u, 0xFEFFu}) CHECK(isGlue(cp));

        for (const uint32_t cp: {uint32_t(' '), uint32_t('-'), 0x2009u, 0x200Bu}) CHECK_FALSE(isGlue(cp));
    }

    TEST_CASE("text chars: unicode spaces other than U+0020 allow a break, the figure space does not") {
        for (const uint32_t cp: {0x2000u, 0x2009u, 0x200Au, 0x205Fu, 0x3000u, 0x1680u})
            CHECK(isOtherBreakableSpace(cp));

        for (const uint32_t cp: {uint32_t(' '), 0x00A0u, 0x2007u, 0x200Bu}) CHECK_FALSE(isOtherBreakableSpace(cp));
    }

    TEST_CASE("text chars: word-spacing applies to the CSS word separator characters") {
        for (const uint32_t cp: {uint32_t(' '), 0x00A0u, 0x1361u, 0x10100u, 0x10101u, 0x1039Fu, 0x1091Fu}) {
            CHECK(isWordSeparator(cp));
        }

        for (const uint32_t cp: {uint32_t('\t'), 0x2009u, 0x3000u}) CHECK_FALSE(isWordSeparator(cp));
    }

    TEST_CASE("text chars: a line may break after hyphens and dashes but not after the non-breaking hyphen") {
        for (const uint32_t cp: {uint32_t('-'), uint32_t('|'), 0x2010u, 0x2013u, 0x2014u, 0x058Au, 0x2E3Au}) {
            CHECK(isBreakAfterDash(cp));
        }

        for (const uint32_t cp: {uint32_t('a'), 0x2011u, 0x00ADu}) CHECK_FALSE(isBreakAfterDash(cp));
    }

    TEST_CASE("text chars: letters cover latin, greek, cyrillic, armenian, hebrew, arabic and ideographs") {
        for (const uint32_t cp:
             {uint32_t('a'), uint32_t('Z'), 0x00E9u, 0x0219u, 0x03B1u, 0x0416u, 0x0561u, 0x05D0u, 0x0628u, 0x1EA1u,
              0x4E00u}) {
            CHECK(isLetter(cp));
        }

        for (const uint32_t cp: {uint32_t('1'), uint32_t(' '), uint32_t('-'), 0x00D7u, 0x00F7u, 0x3001u}) {
            CHECK_FALSE(isLetter(cp));
        }

        CHECK(isAsciiDigit('0'));
        CHECK(isAsciiDigit('9'));
        CHECK_FALSE(isAsciiDigit('a'));
        CHECK_FALSE(isAsciiDigit(0xFF10));
    }

    TEST_CASE("text chars: forEachCodepoint reports each code point with its byte offset") {
        using Pairs = std::vector<std::pair<uint32_t, uint32_t>>;
        CHECK(codepointsWithOffsets("") == Pairs{});
        CHECK(codepointsWithOffsets("a\xC3\xA9\xE5\xAD\x97\xF0\x9F\x98\x80") ==
              Pairs{{0x61, 0}, {0xE9, 1}, {0x5B57, 3}, {0x1F600, 6}});
        CHECK(codepointsWithOffsets("\xC3"
                                    "A") == Pairs{{kReplacementCharacter, 0}, {0x41, 1}});
    }
}
