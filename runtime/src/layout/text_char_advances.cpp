#include "layout/text_char_advances.h"

#include "core/grapheme.h"
#include "layout/text_breaks.h"
#include "layout/text_chars.h"
#include "layout/text_line_breaking.h"
#include "render/glyph_presentation.h"

#include <cstddef>
#include <cstdint>

namespace creact {
    namespace {

        struct GraphemeFlags {
            GraphemeTail tail;

            CharFlags next(uint32_t cp) {
                const bool continues = continuesGrapheme(tail, cp);
                tail = extendGrapheme(tail, cp);

                return continues ? CharFlags::Cluster : CharFlags::None;
            }
        };

        uint16_t runAt(const std::vector<TextRunSegment> &runEnds, uint32_t byte, size_t &seg) {
            if (runEnds.empty()) return 0;

            while (seg + 1 < runEnds.size() && byte >= runEnds[seg].end) ++seg;

            return runEnds[seg].run;
        }

        bool endsKerningPair(const TextChar &c, bool plain) {
            return has(c.flags, CharFlags::Newline | CharFlags::Tab) || (plain && c.cp == '\n');
        }

        bool takesNoAdvance(const TextChar &c, bool plain) {
            return has(c.flags, CharFlags::Hidden) || endsKerningPair(c, plain);
        }

        struct VisibleChars {
            std::vector<uint32_t> cps;
            std::vector<size_t> at;
            std::vector<GlyphAdvance> advances;
        };

        void classifyChars(const TextStyle &s, const std::vector<TextRunSegment> &runEnds, TextLayoutResult &out) {
            out.chars.clear();
            out.chars.reserve(out.display.size());
            GraphemeFlags grapheme;
            size_t seg = 0;
            text_chars::forEachCodepoint(out.display, [&](uint32_t cp, uint32_t byte) {
                TextChar ch;
                ch.cp = cp;
                ch.byte = byte;
                ch.run = runAt(runEnds, byte, seg);
                ch.flags = classifyTextChar(cp, s) | grapheme.next(cp);
                if (!out.chars.empty()) out.chars.back().flags |= presentationFlagOf(cp);
                out.chars.push_back(ch);
            });
        }

        size_t sameRunEnd(const std::vector<TextChar> &chars, size_t begin) {
            size_t end = begin + 1;
            while (end < chars.size() && chars[end].run == chars[begin].run) ++end;

            return end;
        }

        void collectVisible(const std::vector<TextChar> &chars, size_t begin, size_t end, bool plain,
                            VisibleChars &visible) {
            visible.cps.clear();
            visible.at.clear();
            for (size_t i = begin; i < end; ++i) {
                if (takesNoAdvance(chars[i], plain)) continue;

                visible.cps.push_back(presentedCodepoint(chars[i].cp, chars[i].flags));
                visible.at.push_back(i);
            }

            visible.advances.assign(visible.cps.size(), GlyphAdvance{});
        }

        float advanceOf(const RunFont &font, const TextChar &c, const GlyphAdvance &glyph) {
            const float advance = font.advanceOf(glyph) + font.style.letterSpacing;

            return has(c.flags, CharFlags::WordSeparator) ? advance + font.style.wordSpacing : advance;
        }

        bool kernsAcross(const std::vector<TextChar> &chars, size_t prev, size_t next, bool plain) {
            for (size_t i = prev + 1; i < next; ++i) {
                if (endsKerningPair(chars[i], plain)) return false;
            }

            return true;
        }

        void applyAdvances(const RunFont &font, const VisibleChars &visible, std::vector<TextChar> &chars) {
            for (size_t j = 0; j < visible.at.size(); ++j) {
                TextChar &c = chars[visible.at[j]];
                c.advance = advanceOf(font, c, visible.advances[j]);
            }
        }

        void applyKerning(const VisibleChars &visible, bool plain, std::vector<TextChar> &chars) {
            for (size_t j = 1; j < visible.at.size(); ++j) {
                const size_t prev = visible.at[j - 1];
                if (kernsAcross(chars, prev, visible.at[j], plain)) chars[prev].advance += visible.advances[j].kerning;
            }
        }

        void measureSameRun(const RunFont &font, size_t begin, size_t end, bool plain, VisibleChars &visible,
                            std::vector<TextChar> &chars) {
            collectVisible(chars, begin, end, plain, visible);
            font.glyphAdvances(visible.cps, visible.advances);
            applyAdvances(font, visible, chars);
            applyKerning(visible, plain, chars);
        }
    }

    void measureTextChars(const TextStyle &s, const std::vector<RunFont> &fonts,
                          const std::vector<TextRunSegment> &runEnds, TextLayoutResult &out) {
        classifyChars(s, runEnds, out);
        VisibleChars visible;
        for (size_t begin = 0; begin < out.chars.size();) {
            const size_t end = sameRunEnd(out.chars, begin);
            measureSameRun(fonts[out.chars[begin].run], begin, end, s.plain, visible, out.chars);
            begin = end;
        }

        if (!s.plain && whiteSpaceWraps(s.whiteSpace)) markBreakOpportunities(out.chars, s);
    }
}
