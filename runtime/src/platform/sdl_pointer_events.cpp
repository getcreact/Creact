#include "platform/sdl_pointer_events.h"

#include "platform/sdl_key_events.h"

#include <SDL3/SDL.h>

#include <cmath>

namespace creact {
    namespace {
        constexpr Uint64 kPreciseStickyNs = 250ull * 1000ull * 1000ull;

#if defined(SDL_PLATFORM_APPLE)
        constexpr float kPrecisePointsPerUnit = 10.0f;
#else
        constexpr float kPrecisePointsPerUnit = 100.0f;
#endif

        Uint64 lastPreciseWheelNs = 0;

        bool hasFractionalDelta(const SDL_MouseWheelEvent &w) {
            return w.x != std::trunc(w.x) || w.y != std::trunc(w.y);
        }

        bool followsPreciseWheel(const SDL_MouseWheelEvent &w) {
            return lastPreciseWheelNs && w.timestamp >= lastPreciseWheelNs &&
                   w.timestamp - lastPreciseWheelNs <= kPreciseStickyNs;
        }

        bool wheelIsPrecise(const SDL_MouseWheelEvent &w) {
            if (!hasFractionalDelta(w) && !followsPreciseWheel(w)) return false;

            lastPreciseWheelNs = w.timestamp;

            return true;
        }

        creact_event_type touchTypeFor(Uint32 sdlType) {
            switch (sdlType) {
                case SDL_EVENT_FINGER_DOWN: return CREACT_EVENT_TOUCH_DOWN;
                case SDL_EVENT_FINGER_UP: return CREACT_EVENT_TOUCH_UP;
                case SDL_EVENT_FINGER_MOTION: return CREACT_EVENT_TOUCH_MOVE;
                default: return CREACT_EVENT_TOUCH_CANCEL;
            }
        }

        SDL_Window *firstWindow() {
            int count = 0;
            SDL_Window **windows = SDL_GetWindows(&count);
            SDL_Window *first = (windows && count > 0) ? windows[0] : nullptr;
            SDL_free(windows);

            return first;
        }

        SDL_Window *windowForTouch(SDL_WindowID id) {
            if (SDL_Window *win = SDL_GetWindowFromID(id)) return win;

            if (SDL_Window *win = SDL_GetKeyboardFocus()) return win;

            if (SDL_Window *win = SDL_GetMouseFocus()) return win;

            return firstWindow();
        }

        bool isSynthesisedTouch(const SDL_TouchFingerEvent &f) {
            return f.touchID == SDL_MOUSE_TOUCHID || f.touchID == SDL_PEN_TOUCHID;
        }
    }

    bool fillMouseMotion(const SDL_MouseMotionEvent &m, float scale, creact_event *out) {
        if (m.which == SDL_TOUCH_MOUSEID) return false;

        out->type = CREACT_EVENT_POINTER_MOVE;
        out->surface_id = m.windowID;
        out->data.pointer.x = m.x * scale;
        out->data.pointer.y = m.y * scale;
        out->data.pointer.dx = m.xrel * scale;
        out->data.pointer.dy = m.yrel * scale;
        out->data.pointer.pressure = 1.0f;
        out->data.pointer.button = CREACT_POINTER_BUTTON_NONE;
        out->data.pointer.pointer_id = uint32_t(m.which);
        out->data.pointer.modifiers = currentMods();

        return true;
    }

    bool fillMouseButton(Uint32 sdlType, const SDL_MouseButtonEvent &b, float scale, creact_event *out) {
        if (b.which == SDL_TOUCH_MOUSEID) return false;

        out->type = sdlType == SDL_EVENT_MOUSE_BUTTON_DOWN ? CREACT_EVENT_POINTER_DOWN : CREACT_EVENT_POINTER_UP;
        out->surface_id = b.windowID;
        out->data.pointer.x = b.x * scale;
        out->data.pointer.y = b.y * scale;
        out->data.pointer.pressure = 1.0f;
        out->data.pointer.button = int32_t(b.button) - 1;
        out->data.pointer.pointer_id = uint32_t(b.which);
        out->data.pointer.modifiers = currentMods();

        return true;
    }

    bool fillMouseWheel(const SDL_MouseWheelEvent &w, float scale, creact_event *out) {
        const float flip = w.direction == SDL_MOUSEWHEEL_FLIPPED ? -1.0f : 1.0f;
        const bool precise = wheelIsPrecise(w);
        const float unit = precise ? kPrecisePointsPerUnit * scale : 1.0f;
        out->type = CREACT_EVENT_SCROLL;
        out->surface_id = w.windowID;
        out->data.scroll.x = w.mouse_x * scale;
        out->data.scroll.y = w.mouse_y * scale;
        out->data.scroll.delta_x = w.x * flip * unit;
        out->data.scroll.delta_y = w.y * flip * unit;
        out->data.scroll.modifiers = currentMods();
        out->data.scroll.precise = precise ? 1 : 0;

        return true;
    }

    bool fillPointerCrossing(creact_event_type type, const SDL_WindowEvent &win, creact_event *out) {
        out->type = type;
        out->surface_id = win.windowID;

        return true;
    }

    bool fillTouch(Uint32 sdlType, const SDL_TouchFingerEvent &f, creact_event *out) {
        if (isSynthesisedTouch(f)) return false;

        int pw = 0;
        int ph = 0;
        if (SDL_Window *win = windowForTouch(f.windowID)) SDL_GetWindowSizeInPixels(win, &pw, &ph);

        out->type = touchTypeFor(sdlType);
        out->surface_id = f.windowID;
        out->data.pointer.x = f.x * float(pw);
        out->data.pointer.y = f.y * float(ph);
        out->data.pointer.dx = f.dx * float(pw);
        out->data.pointer.dy = f.dy * float(ph);
        out->data.pointer.pressure = f.pressure;
        out->data.pointer.button = CREACT_POINTER_BUTTON_PRIMARY;
        out->data.pointer.pointer_id = uint32_t(f.fingerID);
        out->data.pointer.is_touch = 1;

        return true;
    }
}
