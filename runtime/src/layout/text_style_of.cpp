#include "layout/text_style_of.h"

#include "layout/text_layout_parts.h"
#include "render/text_style.h"

#include <algorithm>
#include <utility>

namespace creact {
    namespace {
        using Paint = PrimitiveNode::Paint;

        TextRunStyle runStyleOf(const Paint &p, uint16_t parent) {
            TextRunStyle r;
            r.family = p.fontFamily;
            r.size = resolvedFontSize(p);
            r.weight = resolvedFontWeight(p);
            r.slant = p.text.fontStyle;
            r.letterSpacing = p.letterSpacing;
            r.wordSpacing = p.text.wordSpacing;
            r.transform = p.text.transform;
            r.lineHeightUnit = p.lineHeightUnit;
            r.lineHeightValue = p.lineHeightValue;
            r.verticalAlign = p.text.verticalAlign;
            r.parent = parent;

            return r;
        }

        uint16_t parentRunOf(const TextSpan &span, size_t index) {
            return span.parent >= 0 && size_t(span.parent) < index ? uint16_t(span.parent + 1) : uint16_t(0);
        }

        TextRunStyle spanRunStyle(const TextSpan &span, size_t index, const std::vector<TextRunStyle> &runs) {
            const uint16_t parentRun = parentRunOf(span, index);
            if (span.node) return runStyleOf(span.node->paint, parentRun);

            TextRunStyle inherited = runs[parentRun];
            inherited.parent = parentRun;
            inherited.verticalAlign = VerticalAlignSpec{};

            return inherited;
        }

        void appendSpanRuns(const Paint &p, std::vector<TextRunStyle> &runs) {
            const std::vector<TextSpan> &spans = p.text.spans;
            runs.reserve(spans.size() + 1);
            runs.push_back(runStyleOf(p, 0));
            runs[0].verticalAlign = VerticalAlignSpec{};
            for (size_t i = 0; i < spans.size(); ++i) runs.push_back(spanRunStyle(spans[i], i, runs));
        }

        std::vector<uint32_t> spanCuts(const std::vector<TextSpan> &spans, uint32_t textSize) {
            std::vector<uint32_t> cuts{0, textSize};
            cuts.reserve(spans.size() * 2 + 2);
            for (const TextSpan &span: spans) {
                cuts.push_back(std::min(span.byteStart, textSize));
                cuts.push_back(std::min(span.byteEnd, textSize));
            }

            std::sort(cuts.begin(), cuts.end());
            cuts.erase(std::unique(cuts.begin(), cuts.end()), cuts.end());

            return cuts;
        }

        void appendSegments(const std::vector<TextSpan> &spans, uint32_t textSize,
                            std::vector<TextRunSegment> &segments) {
            const std::vector<uint32_t> cuts = spanCuts(spans, textSize);
            std::vector<uint16_t> open;
            size_t next = 0;
            for (size_t c = 0; c + 1 < cuts.size(); ++c) {
                while (next < spans.size() && spans[next].byteStart <= cuts[c]) open.push_back(uint16_t(next++));

                while (!open.empty() && spans[open.back()].byteEnd <= cuts[c]) open.pop_back();

                const uint16_t run = open.empty() ? uint16_t(0) : uint16_t(open.back() + 1);
                text_parts::extendSegments(segments, cuts[c + 1], run);
            }
        }
    }

    TextStyle textStyleOfRun(TextRunStyle run, WhiteSpaceMode whiteSpace) {
        TextStyle t;
        t.family = std::move(run.family);
        t.size = run.size;
        t.weight = run.weight;
        t.slant = run.slant;
        t.letterSpacing = run.letterSpacing;
        t.wordSpacing = run.wordSpacing;
        t.transform = run.transform;
        t.whiteSpace = whiteSpace;

        return t;
    }

    TextStyle textStyleOf(const Paint &p) {
        TextStyle s = textStyleOfRun(runStyleOf(p, 0), p.text.whiteSpace);
        s.wordBreak = p.text.wordBreak;
        s.overflowWrap = p.text.overflowWrap;
        s.hyphens = p.text.hyphens;
        s.tabSize = p.text.tabSize;
        s.tabSizePx = p.text.tabSizePx;
        s.textIndent = p.text.textIndent;
        s.textIndentPercent = p.text.textIndentPercent;
        s.lineClamp = p.text.lineClamp;
        s.ellipsis = p.textOverflowEllipsis;
        if (p.text.spans.empty()) return s;

        appendSpanRuns(p, s.runs);
        appendSegments(p.text.spans, uint32_t(p.textValue.size()), s.segments);

        return s;
    }
}
