#include "input/router/text_editing.h"

#include "input/node_coordinates.h"
#include "input/router/context.h"
#include "input/router/event_json.h"
#include "input/router/focus.h"
#include "input/router/focus_order.h"
#include "input/router/key_names.h"
#include "layout/text_metrics.h"
#include "text_edit/field_layout.h"
#include "text_edit/text_boundaries.h"

#include <algorithm>
#include <cmath>
#include <memory>
#include <string>
#include <utility>

namespace creact {
    namespace {
        constexpr int kMaxClickCount = 3;
    }

    TextEditingRouter::TextEditingRouter(RouterContext &ctx, FocusTracker &focus) : ctx_(ctx), focus_(focus) {
    }

    void TextEditingRouter::setClipboard(ClipboardSink sink) {
        clipboard_ = std::move(sink);
    }

    void TextEditingRouter::setPrimarySelection(ClipboardSink sink) {
        primarySelection_ = std::move(sink);
    }

    bool TextEditingRouter::edits(const PrimitiveNode *node) {
        return node && node->type == PrimitiveType::TextInput && !isDisabled(node);
    }

    text_edit::TextEditor TextEditingRouter::editorFor(PrimitiveNode &node) const {
        return text_edit::TextEditor(node, measureGlyphsOf(node), keymap_);
    }

    bool TextEditingRouter::onKey(PrimitiveNode *node, const creact_key_event &key) {
        if (composing_ || !edits(node)) return false;

        text_edit::TextEditor editor = editorFor(*node);
        const text_edit::EditOutcome out = editor.key(editorKeyName(key.key), key.modifiers);
        if (!out.handled) return false;

        if (out.copy && !textEventAllowed(node, out.cut ? "cut" : "copy", out.copyText)) return true;

        if (ctx_.alive(node)) finish(node, out.cut ? editor.cut() : out);

        return true;
    }

    bool TextEditingRouter::textEventAllowed(PrimitiveNode *node, const char *type, std::string_view text) {
        return !ctx_.propagate(node, textJson(type, std::string(text))).defaultPrevented;
    }

    bool TextEditingRouter::allowedAndStillFocused(PrimitiveNode *node, const char *type, std::string_view text) {
        return textEventAllowed(node, type, text) && ctx_.alive(node) && focus_.node() == node;
    }

    bool TextEditingRouter::onText(PrimitiveNode *node, std::string_view text) {
        composing_ = false;
        if (!edits(node)) return false;

        text_edit::TextEditor editor = editorFor(*node);
        const text_edit::EditOutcome out = editor.type(text, std::exchange(composed_, false));
        if (!out.handled) return false;

        finish(node, out);

        return true;
    }

    int TextEditingRouter::clickCountFor(PrimitiveNode &node, const PointerSample &p) const {
        if (p.clicks > 0) return std::min(p.clicks, kMaxClickCount);

        const TextEditState &e = node.input().edit;
        const float slop = ctx_.doubleClickDistance();
        const bool again = e.lastClickMs && p.timeMs - *e.lastClickMs <= ctx_.doubleClickMs() &&
                           std::fabs(p.x - e.lastClickX) <= slop && std::fabs(p.y - e.lastClickY) <= slop;

        return again ? std::min(e.clickCount + 1, kMaxClickCount) : 1;
    }

    void TextEditingRouter::onPointerDown(PrimitiveNode *node, const PointerSample &p) {
        if (!edits(node)) return;

        if (p.button == CREACT_POINTER_BUTTON_MIDDLE) {
            pastePrimarySelectionAt(node, p);

            return;
        }

        if (p.button != CREACT_POINTER_BUTTON_PRIMARY) return;

        const int clicks = clickCountFor(*node, p);
        TextEditState &e = node->editInput().edit;
        e.clickCount = clicks;
        e.lastClickMs = p.timeMs;
        e.lastClickX = p.x;
        e.lastClickY = p.y;

        const Point2D local = localPoint(node, Point2D{p.x, p.y});
        text_edit::TextEditor editor = editorFor(*node);
        const text_edit::EditOutcome out = editor.pointerDown(local.x, local.y, (p.modifiers & CREACT_KMOD_SHIFT) != 0,
                                                              clicks);
        if (p.touch) editor.pointerUp();

        dragNode_ = p.touch ? nullptr : node;
        finish(node, out);
    }

    void TextEditingRouter::onPointerMove(PrimitiveNode *node, float x, float y) {
        if (!node || node != dragNode_ || !ctx_.alive(node)) return;

        const Point2D local = localPoint(node, Point2D{x, y});
        text_edit::TextEditor editor = editorFor(*node);
        finish(node, editor.pointerDrag(local.x, local.y));
    }

    void TextEditingRouter::pastePrimarySelectionAt(PrimitiveNode *node, const PointerSample &p) {
        if (!primarySelection_.read) return;

        const Point2D local = localPoint(node, Point2D{p.x, p.y});
        text_edit::TextEditor editor = editorFor(*node);
        const text_edit::EditOutcome out = editor.pointerDown(local.x, local.y, false, 1);
        editor.pointerUp();
        finish(node, out);
        if (ctx_.alive(node)) requestPaste(node, primarySelection_);
    }

    void TextEditingRouter::onPointerUp() {
        if (dragNode_) {
            dragNode_->editInput().edit.drag = TextEditState::DragUnit::None;
            offerPrimarySelection(*dragNode_);
        }

        dragNode_ = nullptr;
    }

    void TextEditingRouter::offerPrimarySelection(const PrimitiveNode &node) const {
        const TextEditState &e = node.input().edit;
        if (!primarySelection_.write || node.input().secure || !e.hasSelection()) return;

        const std::string selected = node.paint.textValue.substr(e.selectionStart(),
                                                                 e.selectionEnd() - e.selectionStart());
        primarySelection_.write(selected.c_str());
    }

    void TextEditingRouter::onFocusGained(PrimitiveNode *node, text_edit::FocusCause cause) {
        composing_ = false;
        composed_ = false;
        if (!edits(node)) return;

        text_edit::TextEditor editor = editorFor(*node);
        finish(node, editor.focusGained(cause));
    }

    void TextEditingRouter::finish(PrimitiveNode *node, const text_edit::EditOutcome &out) {
        if (out.copy && clipboard_.write) clipboard_.write(out.copyText.c_str());

        if (out.valueChanged || out.selectionChanged) {
            const text_edit::FieldLayout layout(*node, measureGlyphsOf(*node));
            layout.scrollToCaret(node->editInput().edit);
            node->dirtyPaint = true;
            ctx_.visualDirty = true;

            const std::string &value = node->paint.textValue;
            const int32_t start = text_edit::utf16Units(value, node->input().edit.selectionStart());
            const int32_t end = text_edit::utf16Units(value, node->input().edit.selectionEnd());
            if (node != dragNode_) offerPrimarySelection(*node);

            ctx_.propagate(node, out.valueChanged ? changeJson(value, start, end) : selectJson(start, end));
        }

        if (out.paste && ctx_.alive(node)) requestPaste(node, clipboard_);
    }

    void TextEditingRouter::requestPaste(PrimitiveNode *node, const ClipboardSink &source) {
        if (!source.read) return;

        auto request = std::make_shared<PendingPaste>();
        request->node = node;
        request->focusChange = focus_.changeCount();
        paste_ = request;

        const std::weak_ptr<PendingPaste> pending = request;
        source.read([pending](const char *utf8, bool ok) {
            const std::shared_ptr<PendingPaste> r = pending.lock();
            if (!r || r->ready.load(std::memory_order_acquire)) return;

            if (ok && utf8) r->text = utf8;
            r->ready.store(true, std::memory_order_release);
        });

        if (request->ready.load(std::memory_order_acquire)) applyPaste();
    }

    void TextEditingRouter::tick() {
        if (paste_ && paste_->ready.load(std::memory_order_acquire)) applyPaste();
    }

    void TextEditingRouter::applyPaste() {
        const std::shared_ptr<PendingPaste> r = std::move(paste_);
        PrimitiveNode *node = r->node;
        if (!r->text || !ctx_.alive(node) || !ctx_.attached(node)) return;

        if (focus_.node() != node || focus_.changeCount() != r->focusChange || !edits(node)) return;

        const std::string &text = *r->text;
        if (!allowedAndStillFocused(node, "paste", text) || !allowedAndStillFocused(node, "textInput", text)) return;

        text_edit::TextEditor editor = editorFor(*node);
        finish(node, editor.paste(text));
    }

    void TextEditingRouter::forget(const PrimitiveNode *node) {
        if (dragNode_ == node) dragNode_ = nullptr;

        if (paste_ && paste_->node == node) paste_.reset();
    }
}
