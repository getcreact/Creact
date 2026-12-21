#ifndef CREACT_RENDER_BACKEND_DRAW_TEXT_EMITTER_H
#define CREACT_RENDER_BACKEND_DRAW_TEXT_EMITTER_H

#include "render/backend/draw/draw_buffers.h"
#include "render/backend/draw/glyph_emitter.h"
#include "render/backend/draw/text_decorations.h"
#include "render/backend/draw/text_lines.h"
#include "render/backend/text/glyph_source.h"
#include "render/primitive_node.h"
#include "render/text_layout_cache.h"

#include <optional>
#include <string>
#include <vector>

namespace creact {
    struct TextBlock {
        const std::string &text;
        const PrimitiveNode::Paint &paint;
        Color color;
        float opacity = 1.0f;
        float left = 0.0f;
        float top = 0.0f;
        float maxAdvance = 0.0f;
        const PrimitiveNode *node = nullptr;
        bool plain = false;
        DropShadowPaint dropShadow = DropShadowPaint::PerShape;
        TextLayoutCache *lineCache = nullptr;
    };

    class TextEmitter {
    public:
        void begin(GlyphSource *glyphs, float scale, float scaleY);

        void emit(const TextBlock &block, DrawBuffers &out);

        MeasureGlyphSource *measure() { return glyphs_; }

    private:
        struct Layout {
            const TextBlock *block = nullptr;
            const TextLayoutResult *text = nullptr;
            float baseline = 0.0f;
            float lineHeight = 0.0f;
            bool styled = false;
        };

        struct RunDraw {
            GlyphFont font;
            DecorationMetrics decoration;
            const PrimitiveNode::Paint *paint = nullptr;
            float opacity = 1.0f;
            Color color;
            Color background = kTransparent;
            uint16_t parent = 0;
            bool hidden = false;
        };

        struct Pass {
            float dx = 0.0f;
            float dy = 0.0f;
            Color color;
            DrawKind kind = DrawKind::Text;
            float blur = 0.0f;
            bool shadow = false;
        };

        struct LineSpan {
            float x0 = 0.0f;
            float x1 = 0.0f;
            float baseline = 0.0f;
            uint16_t run = 0;
        };

        GlyphFont fontFor(const PrimitiveNode::Paint &paint, void *face) const;

        void *faceFor(const PrimitiveNode::Paint &paint);

        LineMetrics setFont(RunDraw &run, const PrimitiveNode::Paint &paint, void *face);

        const TextLayoutCache &laidOut(const TextBlock &block);

        Layout layoutFor(const TextBlock &block);

        float firstBaseline(const TextBlock &block, const LineMetrics &device, float lineHeight) const;

        void prepareRuns(const TextBlock &block);

        void emitShadowPasses(const Layout &layout, DrawBuffers &out);

        void emitPass(const Layout &layout, const Pass &pass, DrawBuffers &out);

        void emitPlainLines(const Layout &layout, const Pass &pass, DrawBuffers &out);

        LineSpan emitLine(const Layout &layout, const TextLine &line, const LinePlacement &place, float left,
                          float baseline, const GlyphInk &ink, DrawBuffers &out);

        void emitStyledLines(const Layout &layout, const Pass &pass, DrawBuffers &out);

        void collectLineSpans(const Layout &layout, const TextLine &line, const Pass &pass);

        LineSpan lineSpanOf(const Layout &layout, const TextLine &line, const Pass &pass, const RunSpan &span) const;

        float runBaseline(const Layout &layout, const TextLine &line, float dy, uint16_t run) const;

        bool anyRunBackground() const;

        bool runWithin(uint16_t run, uint16_t ancestor) const;

        std::optional<RunSpan> runExtent(uint16_t run) const;

        void emitRunBackgrounds(const Layout &layout, DrawBuffers &out);

        void emitLineBackgrounds(const Layout &layout, const TextLine &line, DrawBuffers &out);

        void emitDecorations(const Pass &pass, bool over, DrawBuffers &out);

        void emitSpanDecorations(const LineSpan &span, const Pass &pass, bool over, DrawBuffers &out);

        void emitDecorationLine(const AppliedDecoration &d, DecorationLines line, const LineSpan &span,
                                const Color &color, float blur, DrawBuffers &out);

        GlyphInk inkOf(const Pass &pass, uint16_t run) const;

        float snapY(float y) const;

        GlyphSource *glyphs_ = nullptr;
        GlyphEmitter glyph_;
        TextLayoutCache scratch_;
        std::vector<LineSpan> spans_;
        std::vector<DecorationRect> rects_;
        std::vector<RunDraw> runs_;
        float scale_ = 1.0f;
        float scaleY_ = 1.0f;
    };
}

#endif
