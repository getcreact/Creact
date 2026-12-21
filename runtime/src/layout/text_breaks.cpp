#include "layout/text_breaks.h"

#include "layout/text_chars.h"
#include "layout/text_layout_parts.h"

namespace creact {
    namespace {

        constexpr uint32_t kZeroWidthSpace = 0x200B;
        constexpr uint32_t kSoftHyphen = 0x00AD;
        constexpr uint32_t kFirstNonAscii = 0x80;

        bool isB2Dash(uint32_t cp) {
            return cp == 0x2014 || cp == 0x2E3A || cp == 0x2E3B;
        }

        CharFlags classify(uint32_t cp, WhiteSpaceMode ws) {
            if (cp == '\n' || cp == text_parts::kLineSeparator) return CharFlags::Newline;

            if (cp == ' ') return CharFlags::Space | CharFlags::WordSeparator;

            if (cp == '\t') {
                return text_parts::preservesSpaces(ws) ? CharFlags::Space | CharFlags::Tab : CharFlags::Space;
            }

            if (cp < kFirstNonAscii) return CharFlags::None;

            if (cp == kSoftHyphen) return CharFlags::SoftHyphen | CharFlags::Hidden;

            CharFlags f = CharFlags::None;
            if (text_chars::isIgnorable(cp)) f |= CharFlags::Hidden;

            if (text_chars::isOtherBreakableSpace(cp)) f |= CharFlags::Space;

            if (text_chars::isWordSeparator(cp)) f |= CharFlags::WordSeparator;

            if (text_chars::isIdeographic(cp)) f |= CharFlags::Cjk;

            return f;
        }

        CharFlags classifyPlain(uint32_t cp) {
            if (cp == '\n') return CharFlags::None;

            return cp == '\t' ? CharFlags::Space : classify(cp, WhiteSpaceMode::Pre);
        }

        bool letterLike(const TextChar &c) {
            return !has(c.flags, CharFlags::Space | CharFlags::Newline | CharFlags::Hidden) && c.cp != kZeroWidthSpace;
        }

        bool opportunityAfter(const std::vector<TextChar> &c, size_t i, const TextStyle &s) {
            const TextChar &a = c[i];
            const TextChar &b = c[i + 1];
            if (has(b.flags, CharFlags::Cluster) || has(a.flags, CharFlags::Newline)) return false;

            if (has(a.flags, CharFlags::Space)) {
                if (has(b.flags, CharFlags::Space)) return s.whiteSpace == WhiteSpaceMode::BreakSpaces;

                return !has(b.flags, CharFlags::Newline);
            }

            if (has(b.flags, CharFlags::Space | CharFlags::Newline)) return false;

            if (a.cp == kZeroWidthSpace) return true;

            if (text_chars::isGlue(a.cp) || text_chars::isGlue(b.cp)) return false;

            if (has(a.flags, CharFlags::SoftHyphen)) return s.hyphens != HyphensMode::None;

            if (text_chars::noBreakBefore(b.cp) || text_chars::noBreakAfter(a.cp)) return false;

            if (text_chars::isBreakAfterDash(a.cp) && i > 0 && letterLike(c[i - 1])) {
                return !(a.cp == '-' && text_chars::isAsciiDigit(b.cp));
            }

            if (isB2Dash(b.cp)) return true;

            if (s.wordBreak != WordBreakMode::KeepAll && (has(a.flags, CharFlags::Cjk) || has(b.flags, CharFlags::Cjk)))
                return true;

            return s.wordBreak == WordBreakMode::BreakAll && letterLike(a) && letterLike(b);
        }
    }

    CharFlags classifyTextChar(uint32_t cp, const TextStyle &s) {
        return s.plain ? classifyPlain(cp) : classify(cp, s.whiteSpace);
    }

    void markBreakOpportunities(std::vector<TextChar> &chars, const TextStyle &s) {
        for (size_t i = 0; i + 1 < chars.size(); ++i) {
            if (opportunityAfter(chars, i, s)) chars[i].flags |= CharFlags::BreakAfter;
        }
    }
}
