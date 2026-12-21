#include "render/backend/draw/text_emitter.h"

#include "layout/text_layout.h"
#include "layout/text_metrics.h"
#include "layout/text_style_of.h"
#include "render/backend/draw/opacity.h"
#include "render/paint_queries.h"
#include "render/text_style.h"

namespace creact {
    namespace {
        TextStyle styleFor(const TextBlock &block) {
            TextStyle style = textStyleOf(block.paint);
            if (!block.plain) return style;

            style.plain = true;
            style.whiteSpace = WhiteSpaceMode::Pre;
            style.wordSpacing = 0.0f;
            style.lineClamp = 0;
            style.ellipsis = false;
            style.textIndent = 0.0f;
            style.textIndentPercent = false;
            if (style.transform != TextTransformMode::Uppercase) style.transform = TextTransformMode::None;

            return style;
        }

        uint16_t parentRunOf(const std::vector<TextSpan> &spans, size_t span) {
            const int32_t p = spans[span].parent;

            return p >= 0 && size_t(p) < span ? uint16_t(p + 1) : uint16_t(0);
        }
    }

    GlyphFont TextEmitter::fontFor(const PrimitiveNode::Paint &paint, void *face) const {
        GlyphFont font;
        font.face = face;
        font.size = resolvedFontSize(paint);
        font.deviceSize = font.size * scale_;
        font.weight = resolvedFontWeight(paint);

        return font;
    }

    void *TextEmitter::faceFor(const PrimitiveNode::Paint &paint) {
        return glyphs_->findFontStyled(paint.fontFamily, resolvedFontWeight(paint), paint.text.fontStyle);
    }

    LineMetrics TextEmitter::setFont(RunDraw &run, const PrimitiveNode::Paint &paint, void *face) {
        run.paint = &paint;
        run.font = fontFor(paint, face);
        const LineMetrics device = glyphs_->lineMetrics(run.font.face, run.font.deviceSize);
        run.decoration = DecorationMetrics{
            run.font.size,
            device.ascent / scale_,
            device.underlinePosition / scale_,
            device.underlineThickness / scale_,
            device.strikeoutPosition / scale_,
            device.strikeoutThickness / scale_,
            device.xHeight / scale_
        };

        return device;
    }

    const TextLayoutCache &TextEmitter::laidOut(const TextBlock &block) {
        if (block.node && !block.plain) return layoutNodeText(glyphs_, *block.node, block.maxAdvance);

        TextLayoutCache &cache = block.lineCache ? *block.lineCache : scratch_;
        layoutText(glyphs_, block.text, styleFor(block), block.plain ? -1.0f : block.maxAdvance, cache);

        return cache;
    }

    TextEmitter::Layout TextEmitter::layoutFor(const TextBlock &block) {
        Layout layout;
        layout.block = &block;
        const TextLayoutCache &cache = laidOut(block);
        layout.text = &cache.result;

        runs_.assign(1, RunDraw{});
        runs_[0].opacity = block.opacity;
        runs_[0].color = premultiplied(block.color, block.opacity);
        const LineMetrics device = setFont(runs_[0], block.paint, const_cast<void *>(cache.font));
        const float ascent = device.ascent / scale_;
        const float descent = device.descent / scale_;
        layout.lineHeight = resolveLineAdvance(block.paint.lineHeightUnit, block.paint.lineHeightValue,
                                               runs_[0].font.size, ascent + descent + device.lineGap / scale_);
        layout.baseline = firstBaseline(block, device, layout.lineHeight);
        layout.styled = !layout.text->runMetrics.empty() && !block.plain;
        if (layout.styled) prepareRuns(block);

        return layout;
    }

    float TextEmitter::firstBaseline(const TextBlock &block, const LineMetrics &device, float lineHeight) const {
        const float ascent = device.ascent / scale_;
        const float descent = device.descent / scale_;
        const bool normal = block.paint.lineHeightUnit == LineHeightUnit::Normal;
        const float halfLeading = block.plain && normal ? 0.0f : (lineHeight - (ascent + descent)) * 0.5f;

        return block.top + halfLeading + ascent;
    }

    void TextEmitter::prepareRuns(const TextBlock &block) {
        const std::vector<TextSpan> &spans = block.paint.text.spans;
        runs_.resize(spans.size() + 1);
        for (size_t i = 0; i < spans.size(); ++i) {
            const uint16_t parentRun = parentRunOf(spans, i);
            RunDraw &run = runs_[i + 1];
            const PrimitiveNode *n = spans[i].node;
            if (!n) {
                run = runs_[parentRun];
                run.background = kTransparent;
                run.parent = parentRun;
                continue;
            }

            const RunDraw &parent = runs_[parentRun];
            run.parent = parentRun;
            run.opacity = parent.opacity * n->paint.opacity;
            run.color = premultiplied(n->paint.textColor, run.opacity);
            run.hidden = visibilityHidden(*n);
            run.background = run.hidden ? kTransparent : premultiplied(n->paint.background, run.opacity);
            setFont(run, n->paint, faceFor(n->paint));
        }
    }
}
