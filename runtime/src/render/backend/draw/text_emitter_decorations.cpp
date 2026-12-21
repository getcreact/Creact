#include "render/backend/draw/text_emitter.h"

#include "render/backend/draw/box_instance.h"
#include "render/backend/draw/opacity.h"

#include <algorithm>

namespace creact {
    namespace {
        constexpr DecorationLines kDecorationLines[] = {
            DecorationLines::Underline, DecorationLines::Overline, DecorationLines::LineThrough
        };

        BoxInstance waveBox(const DecorationRect &r, const Color &fill, float pixel) {
            BoxInstance b = waveLineBox(r.x, r.y - pixel, r.w, r.h + 2.0f * pixel, r.wave);
            setFill(b, fill);

            return b;
        }

        BoxInstance decorationBox(const DecorationRect &r, const Color &fill, float pixel) {
            return r.wavy() ? waveBox(r, fill, pixel) : filledBox(r.x, r.y, r.w, r.h, fill, r.radius);
        }

        bool drawnInThisPhase(DecorationLines line, bool over) {
            return (line == DecorationLines::LineThrough) == over;
        }
    }

    bool TextEmitter::anyRunBackground() const {
        return std::any_of(runs_.begin() + 1, runs_.end(), [](const RunDraw &r) { return r.background.a > 0.0f; });
    }

    bool TextEmitter::runWithin(uint16_t run, uint16_t ancestor) const {
        while (run > ancestor) run = runs_[run].parent;

        return run == ancestor;
    }

    std::optional<RunSpan> TextEmitter::runExtent(uint16_t run) const {
        std::optional<RunSpan> extent;
        for (const LineSpan &span: spans_) {
            if (!runWithin(span.run, run)) continue;

            if (!extent) extent = RunSpan{run, span.x0, span.x1};

            extent->x0 = std::min(extent->x0, span.x0);
            extent->x1 = std::max(extent->x1, span.x1);
        }

        return extent;
    }

    void TextEmitter::emitRunBackgrounds(const Layout &layout, DrawBuffers &out) {
        if (!anyRunBackground()) return;

        for (const TextLine &line: layout.text->lines) {
            spans_.clear();
            collectLineSpans(layout, line, Pass{});
            emitLineBackgrounds(layout, line, out);
        }
    }

    void TextEmitter::emitLineBackgrounds(const Layout &layout, const TextLine &line, DrawBuffers &out) {
        for (uint16_t run = 1; run < runs_.size(); ++run) {
            const RunDraw &draw = runs_[run];
            if (draw.background.a <= 0.0f) continue;

            const std::optional<RunSpan> extent = runExtent(run);
            if (!extent) continue;

            const TextRunMetrics &m = layout.text->runMetrics[run];
            const float h = m.ascent + m.descent;
            const float top = runBaseline(layout, line, 0.0f, run) - m.ascent;
            out.addBox(filledBox(extent->x0, top, extent->x1 - extent->x0, h, draw.background,
                                 std::min(draw.paint->borderRadius, h * 0.5f)));
        }
    }

    void TextEmitter::emitDecorations(const Pass &pass, bool over, DrawBuffers &out) {
        for (const LineSpan &span: spans_) emitSpanDecorations(span, pass, over, out);
    }

    void TextEmitter::emitSpanDecorations(const LineSpan &span, const Pass &pass, bool over, DrawBuffers &out) {
        const RunDraw &run = runs_[span.run];
        if (run.hidden) return;

        const TextParams &t = run.paint->text;
        for (uint8_t i = 0; i < t.appliedCount && i < kMaxAppliedDecorations; ++i) {
            const AppliedDecoration &d = t.applied()[i];
            const Color color = pass.shadow ? pass.color : premultiplied(d.color, run.opacity);
            if (color.a <= 0.0f) continue;

            for (const DecorationLines line: kDecorationLines) {
                if (has(d.lines, line) && drawnInThisPhase(line, over)) {
                    emitDecorationLine(d, line, span, color, pass.blur, out);
                }
            }
        }
    }

    void TextEmitter::emitDecorationLine(const AppliedDecoration &d, DecorationLines line, const LineSpan &span,
                                         const Color &color, float blur, DrawBuffers &out) {
        const float pixel = 1.0f / scaleY_;
        rects_.clear();
        decorationRects(d, line, runs_[span.run].decoration, span.x0, span.x1, span.baseline, pixel, rects_);
        for (const DecorationRect &r: rects_) {
            BoxInstance b = decorationBox(r, color, pixel);
            if (blur > 0.0f) b.blur = blur;

            out.addBox(b);
        }
    }
}
