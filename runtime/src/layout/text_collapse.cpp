#include "layout/text_collapse.h"

#include "layout/text_case.h"
#include "layout/text_chars.h"
#include "layout/text_layout_parts.h"

namespace creact {
    namespace {
        using text_parts::kLineSeparator;

        bool separatesWords(uint32_t cp) {
            return cp == ' ' || cp == '\t' || cp == '\n' || cp == 0x00A0 || cp == 0x3000 ||
                   text_chars::isOtherBreakableSpace(cp);
        }

        struct RunCp {
            uint32_t cp;
            uint16_t run;
        };

        uint32_t cpOf(char c) {
            return uint8_t(c);
        }

        uint32_t cpOf(const RunCp &c) {
            return c.cp;
        }

        void setCp(char &c, uint32_t cp) {
            c = char(cp);
        }

        void setCp(RunCp &c, uint32_t cp) {
            c.cp = cp;
        }

        template<class Seq>
        Seq collapsed(const Seq &src, WhiteSpaceMode mode) {
            Seq out;
            out.reserve(src.size());
            const bool collapse = !text_parts::preservesSpaces(mode);
            const bool keepNewlines = mode != WhiteSpaceMode::Normal && mode != WhiteSpaceMode::NoWrap;
            const auto lastIs = [&out](uint32_t cp) { return !out.empty() && cpOf(out.back()) == cp; };
            const auto popSpaces = [&] {
                while (lastIs(' ')) out.pop_back();
            };
            for (size_t i = 0; i < src.size(); ++i) {
                auto c = src[i];
                if (cpOf(c) == '\r') {
                    if (i + 1 < src.size() && cpOf(src[i + 1]) == '\n') continue;

                    setCp(c, '\n');
                }

                if (!collapse) {
                    out.push_back(c);
                    continue;
                }

                if (cpOf(c) == '\t' || (cpOf(c) == '\n' && !keepNewlines)) setCp(c, ' ');

                const uint32_t cp = cpOf(c);
                if (cp == '\n' || cp == kLineSeparator) {
                    popSpaces();
                } else if (cp == ' ' && (out.empty() || lastIs(' ') || lastIs('\n') || lastIs(kLineSeparator))) {
                    continue;
                }

                out.push_back(c);
            }

            if (collapse) popSpaces();

            return out;
        }

        void appendTransformed(uint32_t cp, TextTransformMode mode, bool &wordStart, std::string &out) {
            const bool separator = separatesWords(cp);
            switch (mode) {
                case TextTransformMode::Uppercase: text_case::appendUpper(cp, out); break;
                case TextTransformMode::Lowercase: appendUtf8(&out, text_case::toLower(cp)); break;
                case TextTransformMode::Capitalize:
                    appendUtf8(&out, !separator && wordStart && text_chars::isLetter(cp) && cp != 0x00DF
                                         ? text_case::toUpper(cp)
                                         : cp);
                    break;
                case TextTransformMode::None: appendUtf8(&out, cp); break;
            }

            if (separator) wordStart = true;
            else if (text_chars::isLetter(cp) || text_chars::isAsciiDigit(cp)) wordStart = false;
        }

        std::vector<RunCp> runCodepoints(const std::string &text, const TextStyle &s) {
            std::vector<RunCp> out;
            out.reserve(text.size());
            size_t seg = 0;
            text_chars::forEachCodepoint(text, [&](uint32_t cp, uint32_t at) {
                while (seg + 1 < s.segments.size() && at >= s.segments[seg].end) ++seg;

                const uint16_t run = s.segments.empty() ? uint16_t(0) : s.segments[seg].run;
                out.push_back(RunCp{cp, run < s.runs.size() ? run : uint16_t(0)});
            });

            return out;
        }
    }

    void displayWithRuns(const std::string &text, const TextStyle &s, std::string &display,
                         std::vector<TextRunSegment> &runEnds) {
        const std::vector<RunCp> cps = collapsed(runCodepoints(text, s), s.whiteSpace);
        display.clear();
        display.reserve(cps.size() + 4);
        runEnds.clear();
        bool wordStart = true;
        for (const RunCp &c: cps) {
            appendTransformed(c.cp, s.runs[c.run].transform, wordStart, display);
            text_parts::extendSegments(runEnds, uint32_t(display.size()), c.run);
        }
    }

    std::string collapseWhiteSpace(const std::string &text, WhiteSpaceMode mode) {
        return collapsed(text, mode);
    }

    std::string transformText(std::string text, TextTransformMode mode) {
        if (mode == TextTransformMode::None) return text;

        std::string out;
        out.reserve(text.size() + 4);
        bool wordStart = true;
        text_chars::forEachCodepoint(text, [&](uint32_t cp, uint32_t) { appendTransformed(cp, mode, wordStart, out); });

        return out;
    }
}
