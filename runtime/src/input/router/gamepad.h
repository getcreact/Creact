#ifndef CREACT_INPUT_ROUTER_GAMEPAD_H
#define CREACT_INPUT_ROUTER_GAMEPAD_H

#include "creact/creact_event.h"

#include <functional>

namespace creact {
    class RouterContext;
    class PointerRouter;
    class KeyboardRouter;
    class FocusTracker;
    class HoverTracker;

    class GamepadRouter {
    public:
        GamepadRouter(RouterContext &ctx, PointerRouter &pointer, KeyboardRouter &keyboard, FocusTracker &focus,
                      HoverTracker &hover)
            : ctx_(ctx), pointer_(pointer), keyboard_(keyboard), focus_(focus), hover_(hover) {}

        void setButtonResolvers(std::function<int()> confirm, std::function<int()> cancel, std::function<int()> action);

        bool onButton(const creact_gamepad_event &ev, bool down);

        bool onAxis(const creact_gamepad_event &ev);

        void tickDpadRepeat(float dt);

        void tickStickScroll(float dt);

        bool tickVirtualCursor(float dt, float width, float height);

        bool animating() const;

    private:
        int confirmButton() const;

        int cancelButton() const;

        bool isActionButton(int button) const;

        bool onDpad(const char *key, bool down);

        bool onConfirm(bool down);

        void focusUnderCursor();

        bool stickDeflected() const;

        void showVirtualCursor(float width, float height);

        void updateStick(float &stick, float value);

        RouterContext &ctx_;
        PointerRouter &pointer_;
        KeyboardRouter &keyboard_;
        FocusTracker &focus_;
        HoverTracker &hover_;
        std::function<int()> resolveConfirm_;
        std::function<int()> resolveCancel_;
        std::function<int()> resolveAction_;
        float leftStickX_ = 0.0f;
        float leftStickY_ = 0.0f;
        float rightStickX_ = 0.0f;
        float rightStickY_ = 0.0f;
        const char *heldDpadKey_ = nullptr;
        float heldDpadTime_ = 0.0f;
        bool confirmPressedAsPointer_ = false;
    };
}

#endif
