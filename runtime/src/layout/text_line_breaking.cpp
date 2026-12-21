#include "layout/text_line_breaking.h"

#include "render/text_style.h"

#include <algorithm>
#include <cmath>
#include <optional>

namespace creact {
    namespace {

        float indentOf(const TextStyle &s, float maxWidth) {
            if (s.plain) return 0.0f;

            if (!s.textIndentPercent) return s.textIndent;

            return maxWidth >= 0.0f ? maxWidth * s.textIndent / 100.0f : 0.0f;
        }

        struct LineEnd {
            uint32_t last = 0;
            uint32_t contentEnd = 0;
            float width = 0.0f;
            bool hyphen = false;
            bool forced = false;
        };

        struct LineCursor {
            float x = 0.0f;
            uint32_t contentEnd = 0;
            float contentW = 0.0f;

            void place(TextChar &c, uint32_t i, bool hangs) {
                c.x = x;
                x += c.advance;
                if (hangs) return;

                contentEnd = i + 1;
                contentW = x;
            }

            LineEnd endBefore(uint32_t i) const { return LineEnd{i, contentEnd, contentW}; }

            LineEnd forcedEnd(uint32_t last) const { return LineEnd{last, contentEnd, contentW, false, true}; }
        };

        class LineBreaker {
        public:
            LineBreaker(TextLayoutResult &r, const TextStyle &s, float maxWidth)
                : r_(r),
                  s_(s),
                  maxWidth_(maxWidth),
                  wrap_(!s.plain && maxWidth >= 0.0f && whiteSpaceWraps(s.whiteSpace)),
                  spacesHang_(s.whiteSpace != WhiteSpaceMode::BreakSpaces),
                  anywhere_(s.overflowWrap != OverflowWrapMode::Normal || s.wordBreak == WordBreakMode::BreakWord) {}

            void run() {
                r_.lines.clear();
                r_.longestLine = 0.0f;
                r_.clamped = false;
                const float indent = indentOf(s_, maxWidth_);
                const auto n = uint32_t(r_.chars.size());
                uint32_t start = 0;
                do {
                    TextLine line = nextLine(start, r_.lines.empty() ? indent : 0.0f);
                    start = line.last;
                    countJustification(line);
                    const bool clampHere = clampsAt(start);
                    r_.longestLine = std::max(r_.longestLine, line.width + line.indent);
                    applyEllipsis(line, clampHere);
                    r_.lines.push_back(line);
                    r_.clamped = clampHere;
                } while (start < n && !r_.clamped);
            }

        private:
            TextLine nextLine(uint32_t start, float indent) {
                const LineEnd end = findLineEnd(start, indent);
                TextLine line;
                line.first = start;
                line.indent = indent;
                line.last = end.last;
                line.contentEnd = end.contentEnd;
                line.width = end.width;
                line.hyphen = end.hyphen;
                line.forced = end.forced;

                return line;
            }

            LineEnd findLineEnd(uint32_t start, float indent) {
                const float avail = maxWidth_ - indent;
                const auto n = uint32_t(r_.chars.size());
                LineCursor cursor{0.0f, start, 0.0f};
                bool overflowing = false;
                std::optional<LineEnd> opportunity;
                for (uint32_t i = start; i < n; ++i) {
                    TextChar &c = r_.chars[i];
                    if (has(c.flags, CharFlags::Newline)) {
                        c.x = cursor.x;

                        return cursor.forcedEnd(i + 1);
                    }

                    if (has(c.flags, CharFlags::Tab)) c.advance = tabAdvance(cursor.x, indent);

                    const bool hangs = hangsAtLineEnd(c);
                    if (i > start && !hangs && overflows(c, cursor.x, avail)) {
                        if (opportunity) return *opportunity;

                        if (canBreakBefore(c, cursor, start)) return cursor.endBefore(i);

                        overflowing = true;
                    }

                    cursor.place(c, i, hangs);
                    if (!has(c.flags, CharFlags::BreakAfter)) continue;

                    const LineEnd end = breakAfter(c, i, cursor);
                    if (overflowing) return end;

                    if (!opportunity || fits(end, avail)) opportunity = end;
                }

                return cursor.forcedEnd(n);
            }

            bool hangsAtLineEnd(const TextChar &c) const { return has(c.flags, CharFlags::Space) && spacesHang_; }

            bool overflows(const TextChar &c, float x, float avail) const {
                return wrap_ && !has(c.flags, CharFlags::Hidden) && x + c.advance > avail + kTextFitTolerance;
            }

            bool canBreakBefore(const TextChar &c, const LineCursor &cursor, uint32_t start) const {
                return anywhere_ && !has(c.flags, CharFlags::Cluster | CharFlags::Space) && cursor.contentEnd > start;
            }

            LineEnd breakAfter(const TextChar &c, uint32_t i, const LineCursor &cursor) const {
                const bool hyphen = has(c.flags, CharFlags::SoftHyphen);
                const float width = cursor.contentW + (hyphen ? r_.hyphenAdvance : 0.0f);

                return LineEnd{i + 1, cursor.contentEnd, width, hyphen};
            }

            static bool fits(const LineEnd &end, float avail) { return end.width <= avail + kTextFitTolerance; }

            float tabAdvance(float x, float indent) const {
                if (r_.tabWidth <= 0.0f) return 0.0f;

                const float at = x + indent;
                float stop = (std::floor(at / r_.tabWidth + 1e-4f) + 1.0f) * r_.tabWidth;
                if (stop - at < r_.tabWidth * 0.0625f) stop += r_.tabWidth;

                return stop - at;
            }

            bool clampsAt(uint32_t next) const {
                return s_.lineClamp > 0 && int(r_.lines.size()) + 1 == s_.lineClamp && next < r_.chars.size() &&
                       !onlySpacesFrom(next);
            }

            void applyEllipsis(TextLine &line, bool clampHere) const {
                if (clampHere && maxWidth_ < 0.0f) {
                    line.ellipsis = true;
                    line.width += r_.ellipsisAdvance;

                    return;
                }

                const float avail = maxWidth_ - line.indent;
                const bool overflowsBox = s_.ellipsis && maxWidth_ >= 0.0f && line.width > avail + kTextFitTolerance;
                if (clampHere || overflowsBox) truncateWithEllipsis(line, avail);
            }

            float endX(const TextLine &line, uint32_t k) const {
                if (k <= line.first) return 0.0f;

                const TextChar &c = r_.chars[k - 1];

                return c.x + c.advance;
            }

            void countJustification(TextLine &line) const {
                uint32_t visible = 0;
                bool anyCjk = false;
                line.separators = 0;
                for (uint32_t k = line.first; k < line.contentEnd; ++k) {
                    const CharFlags flags = r_.chars[k].flags;
                    if (has(flags, CharFlags::Hidden)) continue;

                    if (has(flags, CharFlags::WordSeparator)) ++line.separators;

                    anyCjk = anyCjk || has(flags, CharFlags::Cjk);
                    ++visible;
                }

                line.cjkGaps = anyCjk && visible > 1 ? visible - 1 : 0;
            }

            void truncateWithEllipsis(TextLine &line, float avail) const {
                const float fit = avail - r_.ellipsisAdvance;
                uint32_t k = line.contentEnd;
                while (k > line.first && (endX(line, k) > fit + kTextFitTolerance ||
                                          (k < line.last && has(r_.chars[k].flags, CharFlags::Cluster)))) {
                    --k;
                }

                while (k > line.first && has(r_.chars[k - 1].flags, CharFlags::Space | CharFlags::Hidden)) --k;

                line.contentEnd = k;
                line.width = endX(line, k) + r_.ellipsisAdvance;
                line.hyphen = false;
                line.ellipsis = true;
            }

            bool onlySpacesFrom(uint32_t i) const {
                return std::all_of(r_.chars.begin() + i, r_.chars.end(), [](const TextChar &c) {
                    return has(c.flags, CharFlags::Space | CharFlags::Hidden | CharFlags::Newline);
                });
            }

            TextLayoutResult &r_;
            const TextStyle &s_;
            float maxWidth_;
            bool wrap_;
            bool spacesHang_;
            bool anywhere_;
        };
    }

    bool whiteSpaceWraps(WhiteSpaceMode m) {
        return m == WhiteSpaceMode::Normal || m == WhiteSpaceMode::PreWrap || m == WhiteSpaceMode::PreLine ||
               m == WhiteSpaceMode::BreakSpaces;
    }

    void breakTextLines(TextLayoutResult &r, const TextStyle &s, float maxWidth) {
        LineBreaker(r, s, maxWidth).run();
    }
}
