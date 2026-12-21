#include "input/router/focus.h"

#include "input/node_coordinates.h"
#include "input/router/context.h"
#include "input/router/event_json.h"
#include "input/router/keyboard_scroll.h"
#include "layout/text_metrics.h"
#include "text_edit/input_hints.h"

#include <algorithm>
#include <utility>

namespace creact {
    namespace {
        void markEditFocused(PrimitiveNode &node, bool focused) {
            if (focused || node.hasInput()) node.editInput().edit.focused = focused;
        }

        void markUnfocused(PrimitiveNode &node) {
            markEditFocused(node, false);
            node.paint.focusVisible = false;
        }

        void markFocused(PrimitiveNode &node, bool visible) {
            markEditFocused(node, true);
            node.paint.focusVisible = visible;
        }
    }

    PrimitiveNode *FocusTracker::keyTarget() const {
        return focus_ ? focus_ : ctx_.root;
    }

    void FocusTracker::set(PrimitiveNode *next, text_edit::FocusCause cause) {
        if (focus_ == next) return;

        PrimitiveNode *previous = std::exchange(focus_, next);
        const uint64_t change = ++changes_;
        const auto superseded = [this, change] { return changes_ != change; };
        ctx_.visualDirty = true;
        const bool visible = next && focusVisibleFor(*next, cause);
        if (previous) markUnfocused(*previous);

        if (next) markFocused(*next, visible);

        if (previous) ctx_.propagate(previous, focusJson("blur", cause, ctx_.alive(next) ? next : nullptr, false));

        if (superseded()) return;

        if (focus_) {
            ctx_.propagate(focus_, focusJson("focus", cause, ctx_.alive(previous) ? previous : nullptr, visible));
        }

        if (superseded()) return;

        if (focus_) gainFocus(cause);

        if (!superseded()) publishTextInput();
    }

    void FocusTracker::gainFocus(text_edit::FocusCause cause) {
        if (cause != text_edit::FocusCause::Pointer && ctx_.attached(focus_) && scrollIntoViewNearest(focus_)) {
            ctx_.visualDirty = true;
        }

        if (focusGained_ && ctx_.alive(focus_)) focusGained_(focus_, cause);
    }

    bool FocusTracker::focusVisibleFor(const PrimitiveNode &node, text_edit::FocusCause cause) const {
        if (node.type == PrimitiveType::TextInput || cause == text_edit::FocusCause::Traversal) return true;

        return cause == text_edit::FocusCause::Programmatic && keyboardModality_;
    }

    void FocusTracker::forget(const PrimitiveNode *node) {
        caret_.forget(node);
        if (focus_ != node) return;

        focus_ = nullptr;
        publishTextInput();
    }

    void FocusTracker::releaseDetached() {
        if (!focus_ || ctx_.attached(focus_)) return;

        markUnfocused(*focus_);
        focus_ = nullptr;
    }

    void FocusTracker::setTextInputSink(std::function<void(const TextInputArea &)> sink) {
        textInputSink_ = std::move(sink);
        published_.reset();
        publishTextInput();
    }

    void FocusTracker::publishTextInput() {
        const TextInputArea want = textInputArea();
        if (published_ == want) return;

        published_ = want;
        if (textInputSink_) textInputSink_(want);
    }

    TextInputArea FocusTracker::textInputArea() const {
        TextInputArea area;
        if (!focus_ || focus_->type != PrimitiveType::TextInput) return area;

        area.active = true;
        const FieldCaret caret = caret_.of(*focus_, measureGlyphsOf(*focus_));
        const AffineBounds box = transformedBounds(nodeToScreen(focus_), focus_->layout.x, focus_->layout.y + caret.top,
                                                   focus_->layout.w, caret.height);
        area.x = box.x0;
        area.y = box.y0;
        area.w = box.x1 - box.x0;
        area.h = box.y1 - box.y0;
        const Point2D caretOnScreen = localToScreen(focus_, Point2D{caret.x, caret.top});
        area.caret = std::clamp(caretOnScreen.x - area.x, 0.0f, area.w);
        area.hints = text_edit::inputHintsFor(*focus_);

        return area;
    }
}
