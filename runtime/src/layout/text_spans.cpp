#include "layout/text_spans.h"

#include "layout/inheritance.h"
#include "layout/paint/paint_values.h"
#include "layout/text_chars.h"
#include "render/style/paint_effects.h"

#include <yoga/Yoga.h>

#include <algorithm>
#include <cstdlib>
#include <optional>
#include <span>
#include <string>
#include <utility>

namespace creact {
    namespace {
        void markOwnerChanged(PrimitiveNode *owner) {
            if (!owner) return;

            owner->dirtyPaint = true;
            if (owner->yoga && YGNodeHasMeasureFunc(owner->yoga)) YGNodeMarkDirty(owner->yoga);
        }

        std::optional<std::vector<long long>> parseIntegerList(const std::string &s) {
            std::vector<long long> numbers;
            const char *p = s.c_str();
            while (*p) {
                char *next = nullptr;
                const long long v = std::strtoll(p, &next, 10);
                if (next == p) return std::nullopt;

                numbers.push_back(v);
                p = next;
                if (*p == ',') ++p;
                else if (*p) return std::nullopt;
            }

            return numbers;
        }

        TextSpan spanFromQuad(std::span<const long long, 4> quad, size_t spansSoFar) {
            const long long parent = quad[1];
            const long long start = std::max(0LL, quad[2]);
            TextSpan span;
            span.handle = uint32_t(std::max(0LL, quad[0]));
            span.parent = parent >= 0 && size_t(parent) < spansSoFar ? int32_t(parent) : -1;
            span.start16 = uint32_t(start);
            span.end16 = uint32_t(std::max(start, quad[3]));

            return span;
        }

        std::optional<std::vector<TextSpan>> parseSpans(const std::string &s) {
            const std::optional<std::vector<long long>> numbers = parseIntegerList(s);
            if (!numbers || numbers->size() % 4 != 0) return std::nullopt;

            std::vector<TextSpan> out;
            out.reserve(numbers->size() / 4);
            for (size_t i = 0; i < numbers->size(); i += 4) {
                out.push_back(spanFromQuad(std::span<const long long, 4>(numbers->data() + i, 4), out.size()));
            }

            return out;
        }

        std::vector<TextSpan> parsedSpansOrWarn(const std::string &s) {
            std::optional<std::vector<TextSpan>> spans = parseSpans(s);
            if (spans) return std::move(*spans);

            warnPaintValue("textRuns", s);

            return {};
        }

        std::vector<uint32_t> byteOffsetsByUtf16(const std::string &text) {
            std::vector<uint32_t> out;
            out.reserve(text.size() + 1);
            text_chars::forEachCodepoint(
                text, [&out](uint32_t cp, uint32_t byte) { out.insert(out.end(), size_t(utf16Length(cp)), byte); });
            out.push_back(uint32_t(text.size()));

            return out;
        }

        void resolveSpanBytes(TextParams &t, const std::string &text) {
            const std::vector<uint32_t> bytes = byteOffsetsByUtf16(text);
            const auto byteAt = [&bytes](uint32_t unit) { return bytes[std::min<size_t>(unit, bytes.size() - 1)]; };
            for (TextSpan &span: t.spans) {
                span.byteStart = byteAt(span.start16);
                span.byteEnd = byteAt(span.end16);
            }
        }

        void bindSpanNode(PrimitiveNode *owner, TextSpan &span, size_t index,
                          const std::function<PrimitiveNode *(uint32_t)> &lookup) {
            PrimitiveNode *n = lookup ? lookup(span.handle) : nullptr;
            span.node = n == owner ? nullptr : n;
            if (!span.node) return;

            span.node->paint.text.spanOwner = owner;
            span.node->paint.text.spanIndex = int32_t(index);
        }

        void linkSpanParents(PrimitiveNode *owner, TextParams &t) {
            for (TextSpan &span: t.spans) {
                if (!span.node) continue;

                PrimitiveNode *parent = span.parent >= 0 ? t.spans[size_t(span.parent)].node : nullptr;
                span.node->parent = parent ? parent : owner;
            }
        }

        void detachSpanNode(PrimitiveNode *n) {
            n->paint.text.spanOwner = nullptr;
            n->paint.text.spanIndex = -1;
            n->parent = nullptr;
        }
    }

    void applyTextRuns(PrimitiveNode *node, const PropValue &v) {
        TextParams &t = node->paint.text;
        std::vector<TextSpan> parsed;
        if (const auto *s = std::get_if<std::string>(&v)) parsed = parsedSpansOrWarn(*s);
        else if (!isReset(v)) return;

        for (const TextSpan &old: t.spans) {
            bool kept = false;
            for (TextSpan &span: parsed) {
                if (span.handle != old.handle) continue;

                span.node = old.node;
                kept = true;
            }

            if (!kept && old.node && old.node->paint.text.spanOwner == node) detachSpanNode(old.node);
        }

        t.spans = std::move(parsed);
        t.spansDirty = true;
        markOwnerChanged(node);
    }

    void bindTextSpans(PrimitiveNode *owner, const std::function<PrimitiveNode *(uint32_t)> &lookup) {
        if (!owner) return;

        TextParams &t = owner->paint.text;
        t.spansDirty = false;
        if (t.spans.empty()) return;

        resolveSpanBytes(t, owner->paint.textValue);
        for (size_t i = 0; i < t.spans.size(); ++i) bindSpanNode(owner, t.spans[i], i, lookup);
        linkSpanParents(owner, t);
        markOwnerChanged(owner);
        markStyleStale(owner);
    }

    void unbindTextSpanNode(PrimitiveNode *span) {
        if (!span) return;

        PrimitiveNode *owner = span->paint.text.spanOwner;
        if (!owner) return;

        for (TextSpan &s: owner->paint.text.spans) {
            if (s.node == span) s.node = nullptr;

            if (s.node && s.node->parent == span) s.node->parent = owner;
        }

        detachSpanNode(span);
        markOwnerChanged(owner);
    }

    std::vector<PrimitiveNode *> textSpanNodesBelow(const PrimitiveNode *n) {
        std::vector<PrimitiveNode *> out;
        if (!n) return out;

        const TextParams &t = n->paint.text;
        if (!t.spans.empty()) {
            for (size_t i = t.spans.size(); i-- > 0;) {
                if (t.spans[i].node && t.spans[i].node->paint.text.spanOwner == n) out.push_back(t.spans[i].node);
            }

            return out;
        }

        if (!t.spanOwner || t.spanIndex < 0) return out;

        const std::vector<TextSpan> &spans = t.spanOwner->paint.text.spans;
        for (size_t i = spans.size(); i-- > 0;) {
            if (spans[i].node && int32_t(i) != t.spanIndex && isSpanWithin(spans, int32_t(i), t.spanIndex)) {
                out.push_back(spans[i].node);
            }
        }

        return out;
    }

    bool isSpanWithin(const std::vector<TextSpan> &spans, int32_t span, int32_t ancestor) {
        for (; span != ancestor; span = spans[size_t(span)].parent) {
            if (span < 0) return false;
        }

        return true;
    }
}
