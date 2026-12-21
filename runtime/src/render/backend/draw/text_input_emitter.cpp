#include "render/backend/draw/text_input_emitter.h"

#include "render/backend/draw/box_emitter.h"
#include "render/backend/draw/box_instance.h"
#include "render/backend/draw/opacity.h"
#include "text_edit/field_layout.h"

#include <algorithm>
#include <cmath>
#include <string>

namespace creact {
    namespace {
        using text_edit::ByteRange;
        using text_edit::FieldLayout;

        constexpr float kMinCaretHeight = 8.0f;

        constexpr float kNewlineSelectionEm = 0.25f;

        struct Origin {
            float x;
            float y;
        };

        struct FieldDraw {
            PrimitiveNode &node;
            const FieldLayout &layout;
            Origin origin;
            float opacity;
            DrawBuffers &out;
        };

        float snap(float v) {
            return std::floor(v + 0.5f);
        }

        float sideWidth(float side, float uniform) {
            return side >= 0.0f ? side : uniform;
        }

        void addFill(const FieldDraw &f, float x, float y, float w, float h, const Color &color) {
            f.out.addBox(filledBox(x, y, w, h, premultiplied(color, f.opacity)));
        }

        bool contentOverflows(const PrimitiveNode &n, const FieldLayout &layout) {
            const TextEditState &e = n.input().edit;
            const bool overflows = layout.maxLineWidth() + text_edit::kCaretRoom > layout.contentWidth() ||
                                   (layout.multiline() && layout.textHeight() > layout.contentHeight());

            return overflows || e.scrollX != 0.0f || e.scrollY != 0.0f;
        }

        ClipRect paddingClip(const PrimitiveNode &n, Origin o) {
            const PrimitiveNode::Paint &p = n.paint;
            const float left = sideWidth(p.borderLeftW, p.borderWidth);
            const float top = sideWidth(p.borderTopW, p.borderWidth);
            const float right = sideWidth(p.borderRightW, p.borderWidth);
            const float bottom = sideWidth(p.borderBottomW, p.borderWidth);

            return ClipRect{
                o.x + left, o.y + top, std::max(0.0f, n.layout.w - left - right),
                std::max(0.0f, n.layout.h - top - bottom)
            };
        }

        bool beginContentClip(const FieldDraw &f) {
            if (!contentOverflows(f.node, f.layout)) return false;

            f.out.beginClip(paddingClip(f.node, f.origin));

            return true;
        }

        TextLayoutCache &visibleLineCache(PrimitiveNode &n, size_t slot) {
            std::vector<TextLayoutCache> &lines = n.editInput().visibleLines;
            if (lines.size() <= slot) lines.resize(slot + 1);

            return lines[slot];
        }

        void emitLine(const FieldDraw &f, size_t slot, const std::string &text, const Color &color, float left,
                      float top, TextEmitter &emitter) {
            if (text.empty()) return;

            TextBlock block{text, f.node.paint, color, f.opacity, left, top, f.layout.contentWidth()};
            block.lineCache = &visibleLineCache(f.node, slot);
            block.plain = true;
            emitter.emit(block, f.out);
        }

        void emitPlaceholder(const FieldDraw &f, TextEmitter &text) {
            const TextInputState &input = f.node.input();
            if (input.placeholder.empty() || f.layout.contentWidth() <= 0.0f) return;

            emitLine(f, 0, input.placeholder, input.placeholderColor, f.origin.x + f.layout.contentLeft(),
                     f.origin.y + f.layout.lineTop(0, 0.0f), text);
        }

        bool lineOutsideBox(const FieldDraw &f, float top) {
            return top + f.layout.lineAdvance() < 0.0f || top > f.node.layout.h;
        }

        void emitValue(const FieldDraw &f, TextEmitter &text) {
            const FieldLayout &layout = f.layout;
            const TextEditState &e = f.node.input().edit;
            const std::string &display = layout.display();
            std::string line;
            size_t slot = 0;
            for (size_t i = 0; i < layout.lineCount(); ++i) {
                const float top = layout.lineTop(i, e.scrollY);
                if (lineOutsideBox(f, top)) continue;

                const ByteRange r = layout.line(i);
                const std::string &shown = layout.lineCount() == 1 ? display
                                                                   : line.assign(display, r.begin, r.end - r.begin);
                const float left = f.origin.x + layout.contentLeft() + layout.alignOffset(i) - e.scrollX;
                emitLine(f, slot++, shown, f.node.paint.textColor, left, f.origin.y + top, text);
            }
        }

        void emitSelectionLine(const FieldDraw &f, size_t i, size_t start, size_t end) {
            const FieldLayout &layout = f.layout;
            const TextEditState &e = f.node.input().edit;
            const ByteRange r = layout.line(i);
            const float x0 = snap(f.origin.x + layout.localX(i, std::max(start, r.begin), e.scrollX));
            float x1 = snap(f.origin.x + layout.localX(i, std::min(end, r.end), e.scrollX));
            if (end > r.end && !layout.softBreak(i)) x1 += f.node.paint.fontSize * kNewlineSelectionEm;

            float top = f.origin.y + layout.lineTop(i, e.scrollY);
            float height = layout.lineAdvance();
            if (!layout.multiline()) {
                top += layout.glyphOffset();
                height = layout.glyphHeight();
            }

            const float y0 = snap(top);
            const float y1 = snap(top + height);
            if (x1 > x0 && y1 > y0) addFill(f, x0, y0, x1 - x0, y1 - y0, f.node.input().selectionColor);
        }

        void emitSelection(const FieldDraw &f) {
            const TextEditState &e = f.node.input().edit;
            const size_t start = f.layout.toDisplay(e.selectionStart());
            const size_t end = f.layout.toDisplay(e.selectionEnd());
            for (size_t i = f.layout.lineOf(start); i < f.layout.lineCount(); ++i) {
                if (f.layout.line(i).begin > end) break;

                emitSelectionLine(f, i, start, end);
            }
        }

        const Color &caretColorOf(const PrimitiveNode::Paint &p) {
            return p.text.caretColorSet ? p.text.caretColor : p.textColor;
        }

        void emitCaret(const FieldDraw &f) {
            const FieldLayout &layout = f.layout;
            const TextEditState &e = f.node.input().edit;
            const size_t caret = layout.toDisplay(e.focus);
            const size_t line = layout.caretLine(e);
            const float gap = caret > layout.line(line).begin ? text_edit::kCaretGap : 0.0f;
            const float glyphTop = f.origin.y + layout.lineTop(line, e.scrollY) + layout.glyphOffset();
            const float top = snap(glyphTop);
            const float bottom = snap(glyphTop + layout.glyphHeight());
            addFill(f, snap(f.origin.x + layout.caretLocalX(e)) + gap, top, text_edit::kCaretWidth,
                    std::max(kMinCaretHeight, bottom - top), caretColorOf(f.node.paint));
        }

        void updateFieldScroll(const FieldLayout &layout, TextEditState &edit, bool focused) {
            if (focused) {
                layout.scrollToCaret(edit);

                return;
            }

            edit.scrollX = 0.0f;
            edit.scrollY = 0.0f;
        }
    }

    void emitTextInput(PrimitiveNode &n, float opacity, DrawOffset offset, TextEmitter &text, DrawBuffers &out) {
        emitBox(n, opacity, offset, out);
        text_edit::syncEditState(n);
        const FieldLayout layout(n, text.measure());
        const bool focused = text_edit::showsFocus(n);
        TextEditState &edit = n.editInput().edit;
        updateFieldScroll(layout, edit, focused);

        const FieldDraw f{n, layout, Origin{n.layout.x - offset.x, n.layout.y - offset.y}, opacity, out};
        const bool clipped = beginContentClip(f);
        if (focused && edit.hasSelection()) emitSelection(f);

        if (n.paint.textValue.empty()) emitPlaceholder(f, text);
        else if (layout.contentWidth() > 0.0f) emitValue(f, text);

        if (focused && !edit.hasSelection() && n.input().caretVisible) emitCaret(f);

        if (clipped) out.endClip();
    }
}
