#include "input/router/keyboard.h"

#include "input/command_modifiers.h"
#include "input/node_coordinates.h"
#include "input/router/context.h"
#include "input/router/event_json.h"
#include "input/router/focus.h"
#include "input/router/focus_order.h"
#include "input/router/key_codes.h"
#include "input/router/key_names.h"
#include "input/router/keyboard_scroll.h"
#include "input/router/text_editing.h"
#include "layout/scroll_physics.h"
#include "text_edit/text_boundaries.h"

#include <string>
#include <string_view>
#include <utility>

namespace creact {
    namespace {
        bool noCommandModifier(uint16_t modifiers) {
            return (modifiers & kCommandModifiers) == 0;
        }

        bool isContextMenuKey(std::string_view key, uint16_t modifiers) {
            if (key == "ContextMenu") return true;

            return key == "F10" && (modifiers & CREACT_KMOD_SHIFT) && noCommandModifier(modifiers);
        }

        PointerFields keyboardPointer(double timeMs) {
            PointerFields f;
            f.button = CREACT_POINTER_BUTTON_PRIMARY;
            f.detail = 0;
            f.kind = PointerKind::None;
            f.timeMs = timeMs;

            return f;
        }
    }

    bool KeyboardRouter::repeatsSuppressed() const {
        return ctx_.conventions && ctx_.conventions->keyRepeat == CREACT_KEY_REPEAT_OFF;
    }

    bool KeyboardRouter::onKey(const creact_key_event &raw, bool down, double timeMs) {
        if (down && raw.repeat && repeatsSuppressed()) {
            swallowText_ = true;

            return false;
        }

        const KeyFields k{
            w3cKey(raw.key, raw.modifiers),
            w3cCode(raw.code, raw.key),
            raw.key,
            raw.code,
            raw.modifiers,
            down,
            raw.repeat != 0,
            timeMs
        };
        if (down) focus_.noteKeyboardInput();

        const KeyDelivery sent = sendToKeyTarget(k);
        if (down) swallowText_ = sent.prevented;

        if (sent.prevented) {
            if (k.key == " ") spacePressed_ = nullptr;

            return sent.delivered;
        }

        PrimitiveNode *focused = liveFocus();
        if (down && focused && editing_.onKey(focused, raw)) return true;

        if (down && k.key == "Tab" && noCommandModifier(k.modifiers)) {
            return moveFocusSequentially((k.modifiers & CREACT_KMOD_SHIFT) != 0) || sent.delivered;
        }

        if (runActivation(k)) return true;

        if (!down || (focused && TextEditingRouter::edits(focused))) return sent.delivered;

        if (keyboardScroll(ctx_.root, focused, k.key, k.modifiers, scrollPhysicsFor(ctx_.conventions))) {
            ctx_.visualDirty = true;
            ctx_.hoverDirty = true;

            return true;
        }

        return sent.delivered;
    }

    PrimitiveNode *KeyboardRouter::liveFocus() const {
        PrimitiveNode *focused = focus_.node();

        return ctx_.alive(focused) ? focused : nullptr;
    }

    bool KeyboardRouter::runActivation(const KeyFields &k) {
        PrimitiveNode *focused = liveFocus();
        if (k.key == " " && !k.down) {
            PrimitiveNode *pressed = std::exchange(spacePressed_, nullptr);
            if (!pressed || pressed != focused || !isActivatable(pressed) || !isButtonRole(pressed)) return false;

            click(pressed);

            return true;
        }

        if (!k.down) return false;

        if (k.key == "Enter" && isActivatable(focused) && noCommandModifier(k.modifiers)) {
            click(focused);

            return true;
        }

        if (k.key == " " && focused && isButtonRole(focused) && isActivatable(focused) &&
            noCommandModifier(k.modifiers)) {
            if (!k.repeat) spacePressed_ = focused;

            return true;
        }

        if (isContextMenuKey(k.key, k.modifiers)) {
            openContextMenu(focused ? focused : ctx_.root);

            return true;
        }

        return false;
    }

    void KeyboardRouter::click(PrimitiveNode *node) {
        ctx_.propagate(node, pointerJson("click", keyboardPointer(ctx_.nowMs())));
    }

    void KeyboardRouter::openContextMenu(PrimitiveNode *node) {
        if (!node) return;

        PointerFields f = keyboardPointer(ctx_.nowMs());
        const Point2D center = localToScreen(node, Point2D{node->layout.w * 0.5f, node->layout.h * 0.5f});
        f.x = center.x;
        f.y = center.y;
        ctx_.propagate(node, pointerJson("contextMenu", f));
    }

    bool KeyboardRouter::moveFocusSequentially(bool backward) {
        PrimitiveNode *current = focus_.node();
        PrimitiveNode *next = nextInTabOrder(ctx_.root, ctx_.attached(current) ? current : nullptr, backward);
        if (!next) return false;

        focus_.set(next, text_edit::FocusCause::Traversal);

        return true;
    }

    bool KeyboardRouter::sendSyntheticKey(const char *key, bool down, bool repeat) {
        const KeyFields k{
            w3cKey(key, CREACT_KMOD_NONE), w3cCode(key, key), key, key, CREACT_KMOD_NONE, down, repeat, ctx_.nowMs()
        };
        const KeyDelivery sent = sendToKeyTarget(k);
        if (sent.prevented) return sent.delivered;

        return runActivation(k) || sent.delivered;
    }

    bool KeyboardRouter::onTextInput(const creact_text_event &text) {
        if (std::exchange(swallowText_, false)) return true;

        PrimitiveNode *target = focus_.node();
        const std::string typed = text_edit::stripControls(text.text, false, false);
        if (!target || typed.empty()) return false;

        const InputDispatchResult result = ctx_.propagate(target, textJson("textInput", typed));
        if (!result.defaultPrevented && ctx_.alive(target) && focus_.node() == target) editing_.onText(target, typed);

        return true;
    }

    bool KeyboardRouter::onComposition(const creact_text_event &text) {
        swallowText_ = false;
        editing_.onComposition(text.text);
        PrimitiveNode *target = focus_.node();
        const bool open = text.text[0] != '\0';
        const bool starting = open && !composing_;
        composing_ = open;
        if (!target) return false;

        if (starting) ctx_.propagate(target, textJson("compositionStart", {}));

        if (ctx_.alive(target)) ctx_.propagate(target, compositionJson(text.text, text.cursor, text.length));

        return true;
    }

    bool KeyboardRouter::onCompositionEnd() {
        editing_.onCompositionEnd();
        composing_ = false;
        if (!focus_.node()) return false;

        ctx_.propagate(focus_.node(), textJson("compositionEnd", {}));

        return true;
    }

    void KeyboardRouter::forget(const PrimitiveNode *node) {
        if (spacePressed_ == node) spacePressed_ = nullptr;
    }

    KeyboardRouter::KeyDelivery KeyboardRouter::sendToKeyTarget(const KeyFields &k) {
        PrimitiveNode *target = focus_.keyTarget();
        if (!target) return {};

        const bool prevented = ctx_.propagate(target, keyJson(k)).defaultPrevented;

        return {focus_.node() != nullptr, prevented};
    }
}
