#ifndef CREACT_INPUT_ROUTER_FOCUS_H
#define CREACT_INPUT_ROUTER_FOCUS_H

#include "input/router.h"
#include "input/router/field_caret.h"
#include "render/primitive_node.h"
#include "text_edit/text_editor.h"

#include <cstdint>
#include <functional>
#include <optional>

namespace creact {
    class RouterContext;

    class FocusTracker {
    public:
        explicit FocusTracker(RouterContext &ctx) : ctx_(ctx) {}

        PrimitiveNode *node() const { return focus_; }

        PrimitiveNode *keyTarget() const;

        uint64_t changeCount() const { return changes_; }

        void set(PrimitiveNode *next, text_edit::FocusCause cause = text_edit::FocusCause::Programmatic);

        void noteKeyboardInput() { keyboardModality_ = true; }

        void notePointerInput() { keyboardModality_ = false; }

        void setFocusGainedHook(std::function<void(PrimitiveNode *, text_edit::FocusCause)> hook) {
            focusGained_ = std::move(hook);
        }

        void forget(const PrimitiveNode *node);

        void releaseDetached();

        void setTextInputSink(std::function<void(const TextInputArea &)> sink);

        void publishTextInput();

    private:
        void gainFocus(text_edit::FocusCause cause);

        bool focusVisibleFor(const PrimitiveNode &node, text_edit::FocusCause cause) const;

        TextInputArea textInputArea() const;

        RouterContext &ctx_;
        PrimitiveNode *focus_ = nullptr;
        uint64_t changes_ = 0;
        bool keyboardModality_ = false;
        std::function<void(const TextInputArea &)> textInputSink_;
        std::function<void(PrimitiveNode *, text_edit::FocusCause)> focusGained_;
        std::optional<TextInputArea> published_;
        mutable FieldCaretCache caret_;
    };
}

#endif
