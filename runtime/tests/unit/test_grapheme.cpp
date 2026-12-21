#include "core/grapheme.h"

#include <doctest/doctest.h>

#include <cstdint>
#include <initializer_list>
#include <vector>

namespace creact::test {
    namespace {
        constexpr uint32_t kZwj = 0x200D;
        constexpr uint32_t kMan = 0x1F468;
        constexpr uint32_t kWoman = 0x1F469;
        constexpr uint32_t kGirl = 0x1F467;
        constexpr uint32_t kRegionalD = 0x1F1E9;
        constexpr uint32_t kRegionalE = 0x1F1EA;
        constexpr uint32_t kBlackFlag = 0x1F3F4;
        constexpr uint32_t kCancelTag = 0xE007F;

        std::vector<bool> continuations(std::initializer_list<uint32_t> codepoints) {
            std::vector<bool> out;
            GraphemeTail tail;
            for (const uint32_t cp: codepoints) {
                out.push_back(continuesGrapheme(tail, cp));
                tail = extendGrapheme(tail, cp);
            }

            return out;
        }
    }

    TEST_CASE("grapheme: combining marks, joiners, selectors, skin tones and tags extend a cluster") {
        for (const uint32_t cp:
             {0x0301u, 0x05B0u, 0x064Bu, 0x093Fu, 0x0E31u, 0x200Cu, 0x200Du, 0xFE0Fu, 0x1F3FBu, 0xE0067u, 0xE0100u}) {
            CHECK(isGraphemeExtend(cp));
        }

        for (const uint32_t cp: {uint32_t('e'), 0x00E9u, 0x02FFu, 0x093Du, 0x0E30u, 0x200Bu, 0x1F600u}) {
            CHECK_FALSE(isGraphemeExtend(cp));
        }
    }

    TEST_CASE("grapheme: a combining mark joins its base, not the start of the text") {
        CHECK(continuations({'e', 0x0301, 'x'}) == std::vector<bool>{false, true, false});
        CHECK(continuations({0x0301, 'x'}) == std::vector<bool>{false, false});
    }

    TEST_CASE("grapheme: a ZWJ emoji sequence is one cluster") {
        CHECK(continuations({kMan, kZwj, kWoman, kZwj, kGirl, 'a'}) ==
              std::vector<bool>{false, true, true, true, true, false});
    }

    TEST_CASE("grapheme: regional indicators pair up into flags") {
        CHECK(continuations({kRegionalD, kRegionalE, kRegionalD, kRegionalE, kRegionalD}) ==
              std::vector<bool>{false, true, false, true, false});
    }

    TEST_CASE("grapheme: a tag sequence flag is one cluster") {
        CHECK(continuations({kBlackFlag, 0xE0067, 0xE0062, 0xE0065, 0xE006E, 0xE0067, kCancelTag, 'a'}) ==
              std::vector<bool>{false, true, true, true, true, true, true, false});
    }

    TEST_CASE("grapheme: CRLF is one cluster and other controls stand alone") {
        CHECK(continuations({'\r', '\n'}) == std::vector<bool>{false, true});
        CHECK(continuations({'\n', 0x0301}) == std::vector<bool>{false, false});
        CHECK(continuations({kZwj, '\n'}) == std::vector<bool>{false, false});
        CHECK(continuations({'a', 0x2028, 0x0301}) == std::vector<bool>{false, false, false});
    }
}
