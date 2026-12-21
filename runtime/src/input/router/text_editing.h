#ifndef CREACT_INPUT_ROUTER_TEXT_EDITING_H
#define CREACT_INPUT_ROUTER_TEXT_EDITING_H

#include "input/router.h"
#include "input/router/pointer_sample.h"
#include "render/primitive_node.h"
#include "text_edit/text_editor.h"

#include "creact/creact_event.h"

#include <atomic>
#include <memory>
#include <optional>
#include <string>
#include <string_view>

namespace creact {
    class RouterContext;
    class FocusTracker;

    class TextEditingRouter {
    public:
        TextEditingRouter(RouterContext &ctx, FocusTracker &focus);

        TextEditingRouter(const TextEditingRouter &) = delete;

        TextEditingRouter &operator=(const TextEditingRouter &) = delete;

        void setClipboard(ClipboardSink sink);

        void setPrimarySelection(ClipboardSink sink);

        void setKeymap(text_edit::Keymap keymap) { keymap_ = keymap; }

        static bool edits(const PrimitiveNode *node);

        bool onKey(PrimitiveNode *node, const creact_key_event &key);

        bool onText(PrimitiveNode *node, std::string_view text);

        void onComposition(const char *text) {
            composing_ = text && text[0] != '\0';
            composed_ = composed_ || composing_;
        }

        void onCompositionEnd() { composing_ = false; }

        void onPointerDown(PrimitiveNode *node, const PointerSample &p);

        void onPointerMove(PrimitiveNode *node, float x, float y);

        void onPointerUp();

        void onFocusGained(PrimitiveNode *node, text_edit::FocusCause cause);

        void tick();

        void forget(const PrimitiveNode *node);

    private:
        struct PendingPaste {
            PrimitiveNode *node = nullptr;
            uint64_t focusChange = 0;
            std::atomic<bool> ready = false;
            std::optional<std::string> text;
        };

        text_edit::TextEditor editorFor(PrimitiveNode &node) const;

        void finish(PrimitiveNode *node, const text_edit::EditOutcome &out);

        void requestPaste(PrimitiveNode *node, const ClipboardSink &source);

        void pastePrimarySelectionAt(PrimitiveNode *node, const PointerSample &p);

        void offerPrimarySelection(const PrimitiveNode &node) const;

        void applyPaste();

        int clickCountFor(PrimitiveNode &node, const PointerSample &p) const;

        bool textEventAllowed(PrimitiveNode *node, const char *type, std::string_view text);

        bool allowedAndStillFocused(PrimitiveNode *node, const char *type, std::string_view text);

        RouterContext &ctx_;
        FocusTracker &focus_;
        ClipboardSink clipboard_;
        ClipboardSink primarySelection_;
        text_edit::Keymap keymap_ = text_edit::hostKeymap();
        bool composing_ = false;
        bool composed_ = false;
        PrimitiveNode *dragNode_ = nullptr;
        std::shared_ptr<PendingPaste> paste_;
    };
}

#endif
