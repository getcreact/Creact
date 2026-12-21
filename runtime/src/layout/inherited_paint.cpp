#include "layout/inherited_paint.h"

#include "layout/inheritance.h"
#include "layout/paint/paint_bits.h"

#include <yoga/Yoga.h>

#include <algorithm>
#include <cstdint>

namespace creact {
    namespace {
        using Paint = PrimitiveNode::Paint;

        template<class T>
        void inherit(T &field, const T &parentValue, bool *changed) {
            if (field == parentValue) return;

            field = parentValue;
            *changed = true;
        }

        float scaledFontSize(const LengthPercentage &spec, float base, float textScale) {
            return fontSizeFrom(LengthPercentage{spec.percent, spec.px * textScale}, base);
        }

        float computedFontSize(const Paint &p, const Paint &parent, float textScale) {
            if (!has(p.explicitMask, PaintBits::FontSize)) return parent.fontSize;

            return scaledFontSize(p.fontSizeSpec, parent.fontSize, textScale);
        }

        int relativeWeight(int parent, int8_t direction) {
            if (direction > 0) {
                if (parent < 350) return 400;

                if (parent < 550) return 700;

                return parent < 900 ? 900 : parent;
            }

            if (parent < 100) return parent;

            if (parent < 550) return 100;

            return parent < 750 ? 400 : 700;
        }

        void inheritTextMetrics(TextParams &t, const TextParams &parent, bool *changed) {
            const TextBits mask = t.explicitMask;
            if (!has(mask, TextBits::FontStyle)) inherit(t.fontStyle, parent.fontStyle, changed);

            if (!has(mask, TextBits::WordBreak)) inherit(t.wordBreak, parent.wordBreak, changed);

            if (!has(mask, TextBits::OverflowWrap)) inherit(t.overflowWrap, parent.overflowWrap, changed);

            if (!has(mask, TextBits::Hyphens)) inherit(t.hyphens, parent.hyphens, changed);

            if (!has(mask, TextBits::TabSize)) {
                inherit(t.tabSize, parent.tabSize, changed);
                inherit(t.tabSizePx, parent.tabSizePx, changed);
            }

            if (!has(mask, TextBits::WordSpacing)) inherit(t.wordSpacing, parent.wordSpacing, changed);

            if (!has(mask, TextBits::TextIndent)) {
                inherit(t.textIndent, parent.textIndent, changed);
                inherit(t.textIndentPercent, parent.textIndentPercent, changed);
            }
        }

        void inheritTextShadow(Paint &p, const Paint &parent) {
            if (parent.hasTextShadow()) p.editTextShadow() = parent.textShadow();
            else if (p.hasTextShadow()) p.editTextShadow() = kNoShadows;
        }

        bool outOfFlow(const PrimitiveNode *node) {
            return node->yoga && YGNodeStyleGetPositionType(node->yoga) == YGPositionTypeAbsolute;
        }

        void inheritDecorations(TextParams &t, const TextParams &parent) {
            t.appliedCount = std::min<uint8_t>(parent.appliedCount, uint8_t(kMaxAppliedDecorations));
            std::copy_n(parent.applied().begin(), t.appliedCount, t.editApplied().begin());
        }
    }

    float rootFontSize(const Paint &p, float textScale) {
        return scaledFontSize(p.fontSizeSpec, kDefaultFontSize * textScale, textScale);
    }

    bool inheritMetrics(Paint &p, const Paint &parent, float textScale) {
        const PaintBits mask = p.explicitMask;
        bool changed = false;
        if (!has(mask, PaintBits::FontFamily)) inherit(p.fontFamily, parent.fontFamily, &changed);

        inherit(p.fontSize, computedFontSize(p, parent, textScale), &changed);
        if (!has(mask, PaintBits::FontWeight)) {
            inherit(p.fontWeight, parent.fontWeight, &changed);
        } else if (p.text.fontWeightRelative != 0) {
            inherit(p.fontWeight, relativeWeight(parent.fontWeight, p.text.fontWeightRelative), &changed);
        }

        if (!has(mask, PaintBits::LetterSpacing)) inherit(p.letterSpacing, parent.letterSpacing, &changed);

        if (!has(mask, PaintBits::WhiteSpace)) inherit(p.text.whiteSpace, parent.text.whiteSpace, &changed);

        if (!has(mask, PaintBits::TextTransform)) inherit(p.text.transform, parent.text.transform, &changed);

        if (!has(mask, PaintBits::LineHeight)) {
            inherit(p.lineHeightUnit, parent.lineHeightUnit, &changed);
            inherit(p.lineHeightValue, parent.lineHeightValue, &changed);
        }

        inheritTextMetrics(p.text, parent.text, &changed);

        return changed;
    }

    void inheritAppearance(Paint &p, const Paint &parent) {
        const PaintBits mask = p.explicitMask;
        if (!has(mask, PaintBits::TextColor)) p.textColor = parent.textColor;

        if (!has(mask, PaintBits::TextAlign)) p.textAlign = parent.textAlign;

        if (!has(mask, PaintBits::TextShadow)) inheritTextShadow(p, parent);

        TextParams &t = p.text;
        const TextBits textMask = t.explicitMask;
        if (!has(textMask, TextBits::TextAlignLast)) t.alignLast = parent.text.alignLast;

        if (!has(textMask, TextBits::UnderlineOffset)) t.underlineOffset = parent.text.underlineOffset;

        if (!has(textMask, TextBits::CaretColor)) {
            t.caretColorSet = parent.text.caretColorSet;
            t.caretColor = parent.text.caretColor;
        }
    }

    void resolveDecorations(PrimitiveNode *node, const Paint *parent) {
        TextParams &t = node->paint.text;
        t.appliedCount = 0;
        if (parent && parent->text.appliedCount > 0 && !outOfFlow(node)) inheritDecorations(t, parent->text);

        const TextDecorationSpec &own = t.decoration;
        if (own.lines == DecorationLines::None || t.appliedCount >= kMaxAppliedDecorations) return;

        t.editApplied()[t.appliedCount++] =
            AppliedDecoration{own.lines,     own.style,         own.colorSet ? own.color : node->paint.textColor,
                              own.thickness, t.underlineOffset, node->paint.fontSize};
    }
}
