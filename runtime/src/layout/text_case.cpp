#include "layout/text_case.h"

#include "core/utf8.h"

#include <optional>

namespace creact::text_case {
    namespace {
        bool in(uint32_t cp, uint32_t lo, uint32_t hi) {
            return cp >= lo && cp <= hi;
        }

        struct AlternatingCaseRange {
            uint32_t firstUpper;
            uint32_t lastLower;
        };

        constexpr AlternatingCaseRange kAlternatingCaseRanges[] = {
            {0x0100, 0x012F}, {0x0132, 0x0137}, {0x0139, 0x0148}, {0x014A, 0x0177}, {0x0179, 0x017E}, {0x01CD, 0x01DC},
            {0x01DE, 0x01EF}, {0x01F4, 0x01F5}, {0x01F8, 0x021F}, {0x0222, 0x0233}, {0x0246, 0x024F}, {0x03D8, 0x03EF},
            {0x0460, 0x0481}, {0x048A, 0x04BF}, {0x04C1, 0x04CE}, {0x04D0, 0x052F}, {0x1E00, 0x1E95}, {0x1EA0, 0x1EFF},
        };

        constexpr uint32_t kTitlecaseDigraphUppers[] = {0x01C4, 0x01C7, 0x01CA, 0x01F1};

        std::optional<uint32_t> offsetInAlternatingCaseRange(uint32_t cp) {
            for (const AlternatingCaseRange &range: kAlternatingCaseRanges) {
                if (in(cp, range.firstUpper, range.lastLower)) return cp - range.firstUpper;
            }

            return std::nullopt;
        }

        std::optional<uint32_t> titlecaseDigraphUpper(uint32_t cp) {
            for (const uint32_t upper: kTitlecaseDigraphUppers) {
                if (in(cp, upper, upper + 2)) return upper;
            }

            return std::nullopt;
        }
    }

    uint32_t toUpper(uint32_t cp) {
        if (in(cp, 'a', 'z')) return cp - 0x20;

        if (cp < 0x00B5) return cp;

        if (cp == 0x00B5) return 0x039C;

        if (in(cp, 0x00E0, 0x00FE) && cp != 0x00F7) return cp - 0x20;

        if (cp == 0x00FF) return 0x0178;

        if (cp >= 0x1F00) return cp;

        if (const auto offset = offsetInAlternatingCaseRange(cp)) return *offset % 2 ? cp - 1 : cp;

        if (const auto upper = titlecaseDigraphUpper(cp)) return *upper;

        if (cp == 0x0131) return 'I';

        if (cp == 0x017F) return 'S';

        if (in(cp, 0x03B1, 0x03CB) && cp != 0x03C2) return cp - 0x20;

        if (cp == 0x03C2) return 0x03A3;

        if (cp == 0x03AC) return 0x0386;

        if (in(cp, 0x03AD, 0x03AF)) return cp - 0x25;

        if (cp == 0x03CC) return 0x038C;

        if (in(cp, 0x03CD, 0x03CE)) return cp - 0x3F;

        if (in(cp, 0x0430, 0x044F)) return cp - 0x20;

        if (in(cp, 0x0450, 0x045F)) return cp - 0x50;

        if (cp == 0x04CF) return 0x04C0;

        if (in(cp, 0x0561, 0x0586)) return cp - 0x30;

        return cp;
    }

    uint32_t toLower(uint32_t cp) {
        if (in(cp, 'A', 'Z')) return cp + 0x20;

        if (cp < 0x00C0) return cp;

        if (in(cp, 0x00C0, 0x00DE) && cp != 0x00D7) return cp + 0x20;

        if (cp == 0x1E9E) return 0x00DF;

        if (cp >= 0x1F00) return cp;

        if (cp == 0x0178) return 0x00FF;

        if (cp == 0x0130) return 'i';

        if (const auto offset = offsetInAlternatingCaseRange(cp)) return *offset % 2 ? cp : cp + 1;

        if (const auto upper = titlecaseDigraphUpper(cp)) return *upper + 2;

        if (in(cp, 0x0391, 0x03AB) && cp != 0x03A2) return cp + 0x20;

        if (cp == 0x0386) return 0x03AC;

        if (in(cp, 0x0388, 0x038A)) return cp + 0x25;

        if (cp == 0x038C) return 0x03CC;

        if (in(cp, 0x038E, 0x038F)) return cp + 0x3F;

        if (in(cp, 0x0410, 0x042F)) return cp + 0x20;

        if (in(cp, 0x0400, 0x040F)) return cp + 0x50;

        if (cp == 0x04C0) return 0x04CF;

        if (in(cp, 0x0531, 0x0556)) return cp + 0x30;

        return cp;
    }

    void appendUpper(uint32_t cp, std::string &out) {
        if (cp == 0x00DF) {
            out += "SS";

            return;
        }

        appendUtf8(&out, toUpper(cp));
    }
}
