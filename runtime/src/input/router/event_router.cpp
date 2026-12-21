#include "input/router/event_router.h"

#include "input/router/event_json.h"
#include "input/router/scroll.h"

namespace creact {
    namespace {
        PointerSample pointerSample(const creact_event &ev, SurfaceScale scale, double timeMs) {
            const creact_pointer_event &p = ev.data.pointer;
            PointerSample sample;
            sample.modifiers = p.modifiers;
            sample.timeMs = timeMs;
            sample.x = p.x * scale.x;
            sample.y = p.y * scale.y;
            sample.button = p.button;
            sample.id = p.pointer_id;
            sample.touch = p.is_touch != 0;
            sample.pressure = p.pressure;

            return sample;
        }

        PointerFields wheelFields(const creact_scroll_event &w, SurfaceScale scale, double timeMs, uint32_t buttons) {
            PointerFields f;
            f.x = w.x * scale.x;
            f.y = w.y * scale.y;
            f.modifiers = w.modifiers;
            f.timeMs = timeMs;
            f.buttons = buttons;

            return f;
        }

        bool isTouch(creact_event_type type) {
            return type != CREACT_EVENT_POINTER_MOVE && type != CREACT_EVENT_POINTER_DOWN &&
                   type != CREACT_EVENT_POINTER_UP;
        }
    }

    SurfaceScale logicalPerPhysical(int logicalW, int logicalH, int physicalW, int physicalH) {
        SurfaceScale s;
        if (physicalW > 0) s.x = float(logicalW) / float(physicalW);

        if (physicalH > 0) s.y = float(logicalH) / float(physicalH);

        return s;
    }

    EventRouter::EventRouter(JSRuntime *runtime)
        : ctx(runtime),
          cursor(ctx),
          hover(ctx),
          focus(ctx),
          editing(ctx, focus),
          scrollbars(ctx),
          pointer(ctx, hover, focus, cursor, editing, scrollbars),
          wheel(ctx, hover),
          keyboard(ctx, focus, editing),
          gamepad(ctx, pointer, keyboard, focus, hover),
          pointerState(ctx),
          scrollWatcher(ctx),
          window(ctx) {
        focus.setFocusGainedHook(
            [this](PrimitiveNode *node, text_edit::FocusCause cause) { editing.onFocusGained(node, cause); });
    }

    bool EventRouter::route(const creact_event &ev, SurfaceScale scale) {
        const auto type = static_cast<creact_event_type>(ev.type);
        switch (type) {
            case CREACT_EVENT_POINTER_MOVE:
            case CREACT_EVENT_POINTER_DOWN:
            case CREACT_EVENT_POINTER_UP:
            case CREACT_EVENT_TOUCH_DOWN:
            case CREACT_EVENT_TOUCH_MOVE:
            case CREACT_EVENT_TOUCH_UP:
            case CREACT_EVENT_TOUCH_CANCEL: return routePointer(ev, scale);
            case CREACT_EVENT_POINTER_ENTER: return false;
            case CREACT_EVENT_POINTER_LEAVE: return pointer.onLeaveSurface();
            case CREACT_EVENT_SCROLL: return routeWheel(ev, scale);
            case CREACT_EVENT_KEY_DOWN: return keyboard.onKey(ev.data.key, true, ctx.eventTimeMs(ev.timestamp_ns));
            case CREACT_EVENT_KEY_UP: return keyboard.onKey(ev.data.key, false, ctx.eventTimeMs(ev.timestamp_ns));
            case CREACT_EVENT_TEXT_INPUT: return keyboard.onTextInput(ev.data.text);
            case CREACT_EVENT_TEXT_EDITING: return keyboard.onComposition(ev.data.text);
            case CREACT_EVENT_TEXT_EDITING_DONE: return keyboard.onCompositionEnd();
            case CREACT_EVENT_GAMEPAD_BUTTON_DOWN: return gamepad.onButton(ev.data.gamepad, true);
            case CREACT_EVENT_GAMEPAD_BUTTON_UP: return gamepad.onButton(ev.data.gamepad, false);
            case CREACT_EVENT_GAMEPAD_AXIS: return gamepad.onAxis(ev.data.gamepad);
            case CREACT_EVENT_WINDOW_OCCLUDED:
            case CREACT_EVENT_WINDOW_EXPOSED:
            case CREACT_EVENT_WINDOW_FOCUS_GAINED:
            case CREACT_EVENT_WINDOW_FOCUS_LOST:
            case CREACT_EVENT_APP_FOREGROUND:
            case CREACT_EVENT_APP_BACKGROUND:
            case CREACT_EVENT_APP_DID_RESUME: window.onEvent(type); return false;
            case CREACT_EVENT_NONE:
            case CREACT_EVENT_GAMEPAD_ADDED:
            case CREACT_EVENT_GAMEPAD_REMOVED:
            case CREACT_EVENT_WINDOW_RESIZED:
            case CREACT_EVENT_WINDOW_SCALE_CHANGED:
            case CREACT_EVENT_WINDOW_CLOSE_REQUESTED:
            case CREACT_EVENT_WINDOW_SAFE_AREA_CHANGED:
            case CREACT_EVENT_WINDOW_DISPLAY_CHANGED:
            case CREACT_EVENT_APP_WILL_SUSPEND:
            case CREACT_EVENT_APP_LOW_MEMORY:
            case CREACT_EVENT_APP_QUIT_REQUESTED: return false;
        }

        return false;
    }

    bool EventRouter::routePointer(const creact_event &ev, SurfaceScale scale) {
        const auto type = static_cast<creact_event_type>(ev.type);
        PointerSample p = pointerSample(ev, scale, ctx.eventTimeMs(ev.timestamp_ns));
        if (isTouch(type)) p.touch = true;

        switch (type) {
            case CREACT_EVENT_POINTER_DOWN:
            case CREACT_EVENT_TOUCH_DOWN: pointerState.stampDown(p); return pointer.onDown(p);
            case CREACT_EVENT_POINTER_UP:
            case CREACT_EVENT_TOUCH_UP: pointerState.stampUp(p); return pointer.onUp(p);
            case CREACT_EVENT_POINTER_MOVE: p.buttons = pointerState.buttons(p.id); return pointer.onMouseMove(p);
            case CREACT_EVENT_TOUCH_MOVE: p.buttons = pointerState.buttons(p.id); return pointer.onTouchMove(p);
            case CREACT_EVENT_TOUCH_CANCEL: pointerState.cancel(); return pointer.onCancel(p);
            default: return false;
        }
    }

    bool EventRouter::routeWheel(const creact_event &ev, SurfaceScale scale) {
        const creact_scroll_event &w = ev.data.scroll;
        const PointerFields f = wheelFields(w, scale, ctx.eventTimeMs(ev.timestamp_ns), pointerState.buttons());
        const WheelInput input = wheelInputFor(w, scale.x, scale.y, ctx.conventions);
        PrimitiveNode *target = nullptr;
        if (ctx.wantsEvent("wheel")) {
            target = ctx.hitAt(f.x, f.y);
            if (target && ctx.propagate(target, wheelJson(f, input.x, input.y, input.deltaMode)).defaultPrevented) {
                return true;
            }

            if (target && !ctx.alive(target)) target = nullptr;
        }

        pointer.flushPendingMove();

        return wheel.onWheel(Point2D{f.x, f.y}, target, input, w.modifiers, f.timeMs);
    }

    void EventRouter::forget(PrimitiveNode *node) {
        ctx.noteDestroyed(node);
        ctx.renewGeometry();
        if (hover.leaf() == node) ctx.hoverDirty = true;

        hover.forget(node);
        pointer.forget(node);
        wheel.forget(node);
        focus.forget(node);
        editing.forget(node);
        keyboard.forget(node);
        scrollWatcher.forget(node);
        if (ctx.root == node) ctx.root = nullptr;
    }

    void EventRouter::tick(float dt, float logicalW, float logicalH) {
        releaseDetachedNodes();
        gamepad.tickDpadRepeat(dt);
        gamepad.tickStickScroll(dt);
        pointer.tick(ctx.nowMs());
        const bool virtualCursorMoved = gamepad.tickVirtualCursor(dt, logicalW, logicalH);
        pointer.refreshHover(virtualCursorMoved);
        editing.tick();
        window.noteViewport(logicalW, logicalH);
        scrollWatcher.tick();
        if (gamepad.animating()) ctx.visualDirty = true;

        focus.publishTextInput();
    }

    void EventRouter::releaseDetachedNodes() {
        hover.releaseDetached();
        pointer.releaseDetached();
        focus.releaseDetached();
    }
}
