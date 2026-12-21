#include "render/backend/draw/text_emitter.h"

#include "layout/text_layout.h"
#include "layout/text_run_metrics.h"
#include "render/backend/draw/opacity.h"
#include "render/backend/draw/shadow_blur.h"
#include "render/glyph_presentation.h"

#include <algorithm>
#include <cmath>

namespace creact {
    namespace {

        bool anyTextShadow(const PrimitiveNode::Paint &p) {
            return std::ranges::any_of(p.textShadow(), [](const ShadowSpec &s) { return s.present; });
        }

        LinePlacement placementOf(const TextBlock &block, const TextLine &line) {
            return placeLine(line, block.paint.textAlign, block.paint.text.alignLast, block.maxAdvance);
        }
    }

    void TextEmitter::begin(GlyphSource *glyphs, float scale, float scaleY) {
        glyphs_ = glyphs;
        scale_ = scale;
        scaleY_ = scaleY;
        glyph_.begin(glyphs, scale, scaleY);
    }

    void TextEmitter::emit(const TextBlock &block, DrawBuffers &out) {
        if (!glyphs_ || block.text.empty()) return;

        const Layout layout = layoutFor(block);
        if (layout.styled) emitRunBackgrounds(layout, out);

        emitShadowPasses(layout, out);
        Pass main;
        main.color = runs_[0].color;
        emitPass(layout, main, out);
    }

    void TextEmitter::emitShadowPasses(const Layout &layout, DrawBuffers &out) {
        const PrimitiveNode::Paint &paint = layout.block->paint;
        auto emitShadow = [&](const ShadowSpec &sh) {
            Pass pass;
            pass.dx = sh.offsetX;
            pass.dy = sh.offsetY;
            pass.color = premultipliedShadow(sh, layout.block->opacity);
            pass.blur = clampShadowBlur(sh.blur, kMaxShadowBlur);
            pass.kind = blursOffscreen(pass.blur) ? DrawKind::TextShadow : DrawKind::Text;
            pass.shadow = true;
            emitPass(layout, pass, out);
        };

        const ShadowList &shadows = paint.textShadow();
        for (size_t i = kMaxShadows; i-- > 0;) {
            if (shadows[i].present) emitShadow(shadows[i]);
        }

        const ShadowSpec &dropShadow = paint.decor().filterDropShadow;
        const bool glyphDropShadow = layout.block->dropShadow == DropShadowPaint::PerShape;
        if (glyphDropShadow && dropShadow.present && !anyTextShadow(paint)) emitShadow(dropShadow);
    }

    void TextEmitter::emitPass(const Layout &layout, const Pass &pass, DrawBuffers &out) {
        const size_t first = out.textCount();
        spans_.clear();
        if (layout.styled) emitStyledLines(layout, pass, out);
        else emitPlainLines(layout, pass, out);

        emitDecorations(pass, false, out);
        out.closeTextRun(first, pass.kind, pass.blur);
        emitDecorations(pass, true, out);
    }

    void TextEmitter::emitPlainLines(const Layout &layout, const Pass &pass, DrawBuffers &out) {
        const TextBlock &block = *layout.block;
        const std::vector<TextLine> &lines = layout.text->lines;
        const float firstBaseline = std::floor(layout.baseline + pass.dy + 0.5f);
        for (size_t i = 0; i < lines.size(); ++i) {
            const LinePlacement place = block.plain ? LinePlacement{} : placementOf(block, lines[i]);
            const float baseline = snapY(firstBaseline + layout.lineHeight * float(i));
            spans_.push_back(emitLine(layout, lines[i], place, block.left + pass.dx, baseline, inkOf(pass, 0), out));
        }
    }

    TextEmitter::LineSpan TextEmitter::emitLine(const Layout &layout, const TextLine &line, const LinePlacement &place,
                                                float left, float baseline, const GlyphInk &ink, DrawBuffers &out) {
        const TextLayoutResult &text = *layout.text;
        const auto glyph = [&](uint32_t cp, float pen) { glyph_.emit(runs_[0].font, cp, pen, baseline, ink, out); };
        const float x = left + place.x;
        float end = x;
        forEachPen(text, line, place, left, [&](const TextChar &c, float pen) {
            end = pen + c.advance;
            if (!has(c.flags, CharFlags::Hidden | CharFlags::Tab)) glyph(presentedCodepoint(c.cp, c.flags), pen);
        });
        if (line.contentEnd > line.first && place.charExtra > 0.0f) end -= place.charExtra;

        return LineSpan{x, appendLineMarks(text, line, end, glyph), baseline};
    }

    void TextEmitter::emitStyledLines(const Layout &layout, const Pass &pass, DrawBuffers &out) {
        const TextBlock &block = *layout.block;
        for (const TextLine &line: layout.text->lines) {
            forEachRunSpan(
                *layout.text, line, placementOf(block, line), block.left + pass.dx,
                [&](uint32_t cp, CharFlags flags, uint16_t run, float pen) {
                    if (has(flags, CharFlags::Hidden | CharFlags::Tab) || runs_[run].hidden) return;

                    const float baseline = runBaseline(layout, line, pass.dy, run);
                    glyph_.emit(runs_[run].font, presentedCodepoint(cp, flags), pen, baseline, inkOf(pass, run), out);
                },
                [&](const RunSpan &s) { spans_.push_back(lineSpanOf(layout, line, pass, s)); });
        }
    }

    void TextEmitter::collectLineSpans(const Layout &layout, const TextLine &line, const Pass &pass) {
        const TextBlock &block = *layout.block;
        forEachRunSpan(
            *layout.text, line, placementOf(block, line), block.left + pass.dx,
            [](uint32_t, CharFlags, uint16_t, float) {},
            [&](const RunSpan &s) { spans_.push_back(lineSpanOf(layout, line, pass, s)); });
    }

    TextEmitter::LineSpan TextEmitter::lineSpanOf(const Layout &layout, const TextLine &line, const Pass &pass,
                                                  const RunSpan &span) const {
        return LineSpan{span.x0, span.x1, runBaseline(layout, line, pass.dy, span.run), span.run};
    }

    float TextEmitter::runBaseline(const Layout &layout, const TextLine &line, float dy, uint16_t run) const {
        return snapY(layout.block->top + dy + textRunBaseline(*layout.text, line, run));
    }

    GlyphInk TextEmitter::inkOf(const Pass &pass, uint16_t run) const {
        return GlyphInk{pass.shadow ? pass.color : runs_[run].color, runs_[run].opacity, pass.shadow};
    }

    float TextEmitter::snapY(float y) const {
        return snapToPixel(y, scaleY_);
    }
}
