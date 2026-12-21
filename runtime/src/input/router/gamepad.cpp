#include "input/router/gamepad.h"

#include "input/router/context.h"
#include "input/router/focus.h"
#include "input/router/focus_order.h"
#include "input/router/hover.h"
#include "input/router/keyboard.h"
#include "input/router/pointer.h"
#include "input/router/scroll.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>
#include <utility>

namespace creact {
    namespace {
        constexpr float kDpadRepeatDelay = 0.4f;
        constexpr float kDpadRepeatInterval = 0.1f;
        constexpr float kStickDeadzone = 8000.0f;
        constexpr float kStickRange = 32767.0f - kStickDeadzone;
        constexpr float kStickScrollMaxSpeed = 1400.0f;
        constexpr float kCursorMaxSpeed = 2600.0f;
        constexpr float kCursorMinSpeed = 380.0f;
        constexpr float kCursorSpeedOverTarget = 0.4f;
        constexpr float kCursorSpeedCurve = 1.4f;
        constexpr uint32_t kVirtualCursorPointerId = std::numeric_limits<uint32_t>::max();

        const char *dpadKeyFor(int button) {
            switch (button) {
                case CREACT_GAMEPAD_BUTTON_DPAD_UP: return "ArrowUp";
                case CREACT_GAMEPAD_BUTTON_DPAD_DOWN: return "ArrowDown";
                case CREACT_GAMEPAD_BUTTON_DPAD_LEFT: return "ArrowLeft";
                case CREACT_GAMEPAD_BUTTON_DPAD_RIGHT: return "ArrowRight";
                default: return nullptr;
            }
        }

        float normalizedStick(int32_t raw) {
            const float value = float(raw);
            float normalized = 0.0f;
            if (value > kStickDeadzone) normalized = (value - kStickDeadzone) / kStickRange;

            if (value < -kStickDeadzone) normalized = (value + kStickDeadzone) / kStickRange;

            return std::clamp(normalized, -1.0f, 1.0f);
        }

        bool repeatDue(float heldTime, float dt) {
            if (heldTime < kDpadRepeatDelay) return false;

            const float sinceDelay = heldTime - kDpadRepeatDelay;
            const float previousSinceDelay = sinceDelay - dt;
            const float repeats = std::floor(sinceDelay / kDpadRepeatInterval);
            const float previousRepeats = previousSinceDelay > 0.0f
                                              ? std::floor(previousSinceDelay / kDpadRepeatInterval)
                                              : -1.0f;

            return repeats > previousRepeats;
        }

        float cursorSpeed(float stickX, float stickY, bool overTarget) {
            const float magnitude = std::min(1.0f, std::sqrt(stickX * stickX + stickY * stickY));
            const float eased = std::pow(magnitude, kCursorSpeedCurve);
            const float speed = kCursorMinSpeed + (kCursorMaxSpeed - kCursorMinSpeed) * eased;

            return overTarget ? speed * kCursorSpeedOverTarget : speed;
        }
    }

    void GamepadRouter::setButtonResolvers(std::function<int()> confirm, std::function<int()> cancel,
                                           std::function<int()> action) {
        resolveConfirm_ = std::move(confirm);
        resolveCancel_ = std::move(cancel);
        resolveAction_ = std::move(action);
    }

    bool GamepadRouter::onButton(const creact_gamepad_event &ev, bool down) {
        if (const char *key = dpadKeyFor(ev.button)) return onDpad(key, down);

        if (ev.button == confirmButton()) return onConfirm(down);

        if (ev.button == cancelButton()) return keyboard_.sendSyntheticKey("Escape", down, false);

        if (isActionButton(ev.button)) return keyboard_.sendSyntheticKey("GamepadAction", down, false);

        return false;
    }

    bool GamepadRouter::onAxis(const creact_gamepad_event &ev) {
        const float value = normalizedStick(ev.value);
        switch (ev.axis) {
            case CREACT_GAMEPAD_AXIS_LEFTX: updateStick(leftStickX_, value); return ctx_.cursor.visible;
            case CREACT_GAMEPAD_AXIS_LEFTY: updateStick(leftStickY_, value); return ctx_.cursor.visible;
            case CREACT_GAMEPAD_AXIS_RIGHTX: updateStick(rightStickX_, value); return value != 0.0f;
            case CREACT_GAMEPAD_AXIS_RIGHTY: updateStick(rightStickY_, value); return value != 0.0f;
            default: return false;
        }
    }

    void GamepadRouter::tickDpadRepeat(float dt) {
        if (!heldDpadKey_) return;

        heldDpadTime_ += dt;
        if (repeatDue(heldDpadTime_, dt)) keyboard_.sendSyntheticKey(heldDpadKey_, true, true);
    }

    void GamepadRouter::tickStickScroll(float dt) {
        if (rightStickX_ == 0.0f && rightStickY_ == 0.0f) return;

        const float vx = rightStickX_ * std::abs(rightStickX_) * kStickScrollMaxSpeed;
        const float vy = rightStickY_ * std::abs(rightStickY_) * kStickScrollMaxSpeed;
        PrimitiveNode *start = focus_.node() ? focus_.node() : hover_.leaf();
        const ScrollRoute route = routeScroll(start, vx, vy);
        if (!route.target) return;

        if (scrollBy(route.target, route.dx * dt, route.dy * dt)) ctx_.visualDirty = true;

        ctx_.hoverDirty = true;
    }

    bool GamepadRouter::tickVirtualCursor(float dt, float width, float height) {
        if (!stickDeflected()) return false;

        if (!ctx_.cursor.visible) showVirtualCursor(width, height);

        VirtualCursor &cursor = ctx_.cursor;
        const float speed = cursorSpeed(leftStickX_, leftStickY_, hover_.leaf() != nullptr);
        const float beforeX = cursor.x;
        const float beforeY = cursor.y;
        cursor.x = std::clamp(cursor.x + leftStickX_ * speed * dt, 0.0f, width);
        cursor.y = std::clamp(cursor.y + leftStickY_ * speed * dt, 0.0f, height);
        const bool moved = cursor.x != beforeX || cursor.y != beforeY;
        if (moved) ctx_.visualDirty = true;

        return moved;
    }

    bool GamepadRouter::animating() const {
        return heldDpadKey_ || rightStickX_ != 0.0f || rightStickY_ != 0.0f || stickDeflected();
    }

    int GamepadRouter::confirmButton() const {
        const int resolved = resolveConfirm_ ? resolveConfirm_() : -1;

        return resolved >= 0 ? resolved : int(CREACT_GAMEPAD_BUTTON_SOUTH);
    }

    int GamepadRouter::cancelButton() const {
        const int resolved = resolveCancel_ ? resolveCancel_() : -1;

        return resolved >= 0 ? resolved : int(CREACT_GAMEPAD_BUTTON_EAST);
    }

    bool GamepadRouter::isActionButton(int button) const {
        return resolveAction_ && button == resolveAction_();
    }

    bool GamepadRouter::onDpad(const char *key, bool down) {
        if (ctx_.cursor.visible) {
            if (down) focusUnderCursor();

            ctx_.visualDirty = true;
            ctx_.cursor.visible = false;
        }

        if (down) {
            heldDpadKey_ = key;
            heldDpadTime_ = 0.0f;
        } else if (heldDpadKey_ && std::strcmp(heldDpadKey_, key) == 0) {
            heldDpadKey_ = nullptr;
        }

        return keyboard_.sendSyntheticKey(key, down, false);
    }

    bool GamepadRouter::onConfirm(bool down) {
        if (down) confirmPressedAsPointer_ = ctx_.cursor.visible;

        if (!confirmPressedAsPointer_) return keyboard_.sendSyntheticKey("Enter", down, false);

        PointerSample sample;
        sample.x = ctx_.cursor.x;
        sample.y = ctx_.cursor.y;
        sample.button = CREACT_POINTER_BUTTON_PRIMARY;
        sample.id = kVirtualCursorPointerId;
        if (down) {
            pointer_.press(sample);
        } else {
            pointer_.release(sample);
            confirmPressedAsPointer_ = false;
        }

        return true;
    }

    void GamepadRouter::focusUnderCursor() {
        if (PrimitiveNode *target = focusTargetFor(hover_.leaf())) focus_.set(target);
    }

    bool GamepadRouter::stickDeflected() const {
        return leftStickX_ != 0.0f || leftStickY_ != 0.0f;
    }

    void GamepadRouter::showVirtualCursor(float width, float height) {
        ctx_.cursor.visible = true;
        ctx_.cursor.x = width * 0.5f;
        ctx_.cursor.y = height * 0.5f;
        ctx_.visualDirty = true;
        ctx_.hoverDirty = true;
    }

    void GamepadRouter::updateStick(float &stick, float value) {
        if (stick == value) return;

        stick = value;
        ctx_.visualDirty = true;
    }
}
