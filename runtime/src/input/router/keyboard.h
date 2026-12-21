#ifndef CREACT_INPUT_ROUTER_KEYBOARD_H
#define CREACT_INPUT_ROUTER_KEYBOARD_H

#include "input/router/event_fields.h"

#include "creact/creact_event.h"

namespace creact {
    struct PrimitiveNode;
    class RouterContext;
    class FocusTracker;
    class TextEditingRouter;

    class KeyboardRouter {
    public:
        KeyboardRouter(RouterContext &ctx, FocusTracker &focus, TextEditingRouter &editing)
            : ctx_(ctx), focus_(focus), editing_(editing) {}

        bool onKey(const creact_key_event &key, bool down, double timeMs);

        bool sendSyntheticKey(const char *key, bool down, bool repeat);

        bool onTextInput(const creact_text_event &text);

        bool onComposition(const creact_text_event &text);

        bool onCompositionEnd();

        void forget(const PrimitiveNode *node);

    private:
        struct KeyDelivery {
            bool delivered = false;
            bool prevented = false;
        };

        KeyDelivery sendToKeyTarget(const KeyFields &k);

        PrimitiveNode *liveFocus() const;

        bool repeatsSuppressed() const;

        bool runActivation(const KeyFields &k);

        bool moveFocusSequentially(bool backward);

        void click(PrimitiveNode *node);

        void openContextMenu(PrimitiveNode *node);

        RouterContext &ctx_;
        FocusTracker &focus_;
        TextEditingRouter &editing_;
        PrimitiveNode *spacePressed_ = nullptr;
        bool composing_ = false;
        bool swallowText_ = false;
    };
}

#endif
