#include "layout/text_span_geometry.h"

#include "layout/text_layout.h"
#include "layout/text_metrics.h"
#include "layout/text_run_metrics.h"
#include "layout/text_spans.h"
#include "render/backend/draw/text_lines.h"
#include "render/paint_queries.h"

#include <algorithm>
#include <optional>

namespace creact {
    namespace {
        struct TextRunBox {
            uint16_t run = 0;
            uint32_t line = 0;
            TextSpanRect rect;
        };

        int32_t innermostSpanOf(uint16_t run, const std::vector<TextSpan> &spans) {
            return run <= spans.size() ? int32_t(run) - 1 : -1;
        }

        bool takesPointer(const PrimitiveNode *n) {
            return n && !n->pointerEventsNone && !visibilityHidden(*n);
        }

        PrimitiveNode *pointerSpanOfRun(uint16_t run, const std::vector<TextSpan> &spans) {
            for (int32_t i = innermostSpanOf(run, spans); i >= 0; i = spans[size_t(i)].parent) {
                if (takesPointer(spans[size_t(i)].node)) return spans[size_t(i)].node;
            }

            return nullptr;
        }

        TextSpanRect united(const TextSpanRect &a, const TextSpanRect &b) {
            const float x1 = std::max(a.x + a.w, b.x + b.w);
            const float y1 = std::max(a.y + a.h, b.y + b.h);
            const float x = std::min(a.x, b.x);
            const float y = std::min(a.y, b.y);

            return TextSpanRect{x, y, x1 - x, y1 - y};
        }

        void uniteInto(std::optional<TextSpanRect> &bounds, const TextSpanRect &rect) {
            bounds = bounds ? united(*bounds, rect) : rect;
        }

        float contentWidth(const PrimitiveNode &owner) {
            return std::max(0.0f, owner.layout.w - owner.layout.padL - owner.layout.padR);
        }

        const TextLayoutResult *spanTextLayout(PrimitiveNode &owner) {
            const PrimitiveNode::Paint &p = owner.paint;
            if (p.text.spans.empty() || owner.type != PrimitiveType::Text) return nullptr;

            const TextLayoutResult &r = layoutNodeText(measureGlyphsOf(owner), owner, contentWidth(owner)).result;

            return r.runMetrics.empty() ? nullptr : &r;
        }

        bool lineContainsY(const PrimitiveNode &owner, const TextLine &line, float y) {
            const float top = owner.layout.padT + line.top;

            return y >= top && y < top + line.height;
        }

        TextSpanRect runRect(const PrimitiveNode &owner, const TextLayoutResult &r, const TextLine &line,
                             const RunSpan &s) {
            const TextRunMetrics &m = r.runMetrics[s.run];
            const float top = owner.layout.padT + textRunBaseline(r, line, s.run) - m.ascent;

            return TextSpanRect{owner.layout.padL + s.x0, top, s.x1 - s.x0, m.ascent + m.descent};
        }

        template<class OnBox>
        void forEachRunBoxOnLine(const PrimitiveNode &owner, const TextLayoutResult &r, uint32_t lineIndex,
                                 OnBox &&onBox) {
            const PrimitiveNode::Paint &p = owner.paint;
            const TextLine &line = r.lines[lineIndex];
            const LinePlacement place = placeLine(line, p.textAlign, p.text.alignLast, contentWidth(owner));
            forEachRunSpan(
                r, line, place, 0.0f, [](uint32_t, CharFlags, uint16_t, float) {},
                [&](const RunSpan &s) { onBox(TextRunBox{s.run, lineIndex, runRect(owner, r, line, s)}); });
        }

        template<class OnBox>
        void forEachRunBox(PrimitiveNode &owner, OnBox &&onBox) {
            const TextLayoutResult *r = spanTextLayout(owner);
            if (!r) return;

            for (uint32_t li = 0; li < r->lines.size(); ++li) forEachRunBoxOnLine(owner, *r, li, onBox);
        }

        std::vector<std::optional<TextSpanRect>> spanBounds(PrimitiveNode &owner) {
            const std::vector<TextSpan> &spans = owner.paint.text.spans;
            std::vector<std::optional<TextSpanRect>> bounds(spans.size());
            forEachRunBox(owner, [&](const TextRunBox &b) {
                for (int32_t i = innermostSpanOf(b.run, spans); i >= 0; i = spans[size_t(i)].parent) {
                    uniteInto(bounds[size_t(i)], b.rect);
                }
            });

            return bounds;
        }

        TextSpanPlacementKey placementKeyOf(const PrimitiveNode &owner, uint32_t generation) {
            return TextSpanPlacementKey{generation,        contentWidth(owner),   owner.layout.padL,
                                        owner.layout.padT, owner.paint.textAlign, owner.paint.text.alignLast};
        }

        const std::vector<std::optional<TextSpanRect>> &placedSpanBounds(PrimitiveNode &owner) {
            spanTextLayout(owner);
            TextCaches &caches = owner.textCaches();
            const TextSpanPlacementKey key = placementKeyOf(owner, caches.layout.generation);
            if (caches.spans.key == key && caches.spans.bounds.size() == owner.paint.text.spans.size()) {
                return caches.spans.bounds;
            }

            caches.spans.bounds = spanBounds(owner);
            caches.spans.key = key;

            return caches.spans.bounds;
        }

        void setSpanBox(PrimitiveNode *node, const PrimitiveNode &owner, const TextSpanRect &rect) {
            node->layout.x = owner.layout.x + rect.x;
            node->layout.y = owner.layout.y + rect.y;
            node->layout.w = rect.w;
            node->layout.h = rect.h;
            node->layout.padL = node->layout.padT = node->layout.padR = node->layout.padB = 0.0f;
            node->layout.contentW = rect.w;
            node->layout.contentH = rect.h;
        }
    }

    PrimitiveNode *textSpanAt(PrimitiveNode &owner, float localX, float localY) {
        const TextLayoutResult *r = spanTextLayout(owner);
        if (!r) return nullptr;

        for (uint32_t li = 0; li < r->lines.size(); ++li) {
            if (!lineContainsY(owner, r->lines[li], localY)) continue;

            std::optional<uint16_t> hitRun;
            forEachRunBoxOnLine(owner, *r, li, [&](const TextRunBox &b) {
                if (!hitRun && localX >= b.rect.x && localX < b.rect.x + b.rect.w) hitRun = b.run;
            });
            if (hitRun) return pointerSpanOfRun(*hitRun, owner.paint.text.spans);
        }

        return nullptr;
    }

    void placeTextSpans(PrimitiveNode *owner) {
        if (!owner || owner->paint.text.spans.empty()) return;

        const std::vector<std::optional<TextSpanRect>> &bounds = placedSpanBounds(*owner);
        const std::vector<TextSpan> &spans = owner->paint.text.spans;
        const TextSpanRect atContentOrigin{owner->layout.padL, owner->layout.padT};
        for (size_t i = 0; i < spans.size(); ++i) {
            if (spans[i].node) setSpanBox(spans[i].node, *owner, bounds[i].value_or(atContentOrigin));
        }
    }

    std::vector<TextSpanRect> textSpanRects(const PrimitiveNode &span) {
        std::vector<TextSpanRect> out;
        PrimitiveNode *owner = span.paint.text.spanOwner;
        const int32_t index = span.paint.text.spanIndex;
        if (!owner || index < 0) return out;

        const std::vector<TextSpan> &spans = owner->paint.text.spans;
        std::optional<uint32_t> lastLine;
        forEachRunBox(*owner, [&](const TextRunBox &b) {
            if (!isSpanWithin(spans, innermostSpanOf(b.run, spans), index)) return;

            const TextSpanRect r{owner->layout.x + b.rect.x, owner->layout.y + b.rect.y, b.rect.w, b.rect.h};
            if (lastLine == b.line) {
                out.back() = united(out.back(), r);
            } else {
                out.push_back(r);
                lastLine = b.line;
            }
        });

        return out;
    }
}
