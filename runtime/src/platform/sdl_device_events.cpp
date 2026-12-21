#include "platform/sdl_device_events.h"

#include <SDL3/SDL.h>

namespace creact {
    namespace {
        creact_event_type windowTypeFor(Uint32 sdlType) {
            switch (sdlType) {
                case SDL_EVENT_WINDOW_RESIZED: return CREACT_EVENT_WINDOW_RESIZED;
                case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
                case SDL_EVENT_WINDOW_DISPLAY_SCALE_CHANGED: return CREACT_EVENT_WINDOW_SCALE_CHANGED;
                case SDL_EVENT_WINDOW_EXPOSED:
                case SDL_EVENT_WINDOW_RESTORED:
                case SDL_EVENT_WINDOW_SHOWN: return CREACT_EVENT_WINDOW_EXPOSED;
                case SDL_EVENT_WINDOW_OCCLUDED:
                case SDL_EVENT_WINDOW_MINIMIZED:
                case SDL_EVENT_WINDOW_HIDDEN: return CREACT_EVENT_WINDOW_OCCLUDED;
                case SDL_EVENT_WINDOW_FOCUS_GAINED: return CREACT_EVENT_WINDOW_FOCUS_GAINED;
                case SDL_EVENT_WINDOW_FOCUS_LOST: return CREACT_EVENT_WINDOW_FOCUS_LOST;
                case SDL_EVENT_WINDOW_CLOSE_REQUESTED: return CREACT_EVENT_WINDOW_CLOSE_REQUESTED;
                case SDL_EVENT_WINDOW_SAFE_AREA_CHANGED: return CREACT_EVENT_WINDOW_SAFE_AREA_CHANGED;
                case SDL_EVENT_WINDOW_DISPLAY_CHANGED: return CREACT_EVENT_WINDOW_DISPLAY_CHANGED;
                default: return CREACT_EVENT_NONE;
            }
        }

        creact_event_type appTypeFor(Uint32 sdlType) {
            switch (sdlType) {
                case SDL_EVENT_WILL_ENTER_FOREGROUND: return CREACT_EVENT_APP_FOREGROUND;
                case SDL_EVENT_DID_ENTER_FOREGROUND: return CREACT_EVENT_APP_DID_RESUME;
                case SDL_EVENT_WILL_ENTER_BACKGROUND: return CREACT_EVENT_APP_BACKGROUND;
                case SDL_EVENT_DID_ENTER_BACKGROUND: return CREACT_EVENT_APP_WILL_SUSPEND;
                case SDL_EVENT_LOW_MEMORY: return CREACT_EVENT_APP_LOW_MEMORY;
                case SDL_EVENT_TERMINATING:
                case SDL_EVENT_QUIT: return CREACT_EVENT_APP_QUIT_REQUESTED;
                default: return CREACT_EVENT_NONE;
            }
        }
    }

    bool fillGamepadButton(Uint32 sdlType, const SDL_GamepadButtonEvent &b, creact_event *out) {
        out->type = sdlType == SDL_EVENT_GAMEPAD_BUTTON_DOWN ? CREACT_EVENT_GAMEPAD_BUTTON_DOWN
                                                             : CREACT_EVENT_GAMEPAD_BUTTON_UP;
        out->data.gamepad.device_id = uint32_t(b.which);
        out->data.gamepad.button = int32_t(b.button);
        out->data.gamepad.axis = CREACT_GAMEPAD_AXIS_INVALID;

        return true;
    }

    bool fillGamepadAxis(const SDL_GamepadAxisEvent &a, creact_event *out) {
        out->type = CREACT_EVENT_GAMEPAD_AXIS;
        out->data.gamepad.device_id = uint32_t(a.which);
        out->data.gamepad.button = CREACT_GAMEPAD_BUTTON_INVALID;
        out->data.gamepad.axis = int32_t(a.axis);
        out->data.gamepad.value = int32_t(a.value);

        return true;
    }

    bool fillGamepadDevice(Uint32 sdlType, const SDL_GamepadDeviceEvent &d, creact_event *out) {
        out->type = sdlType == SDL_EVENT_GAMEPAD_ADDED ? CREACT_EVENT_GAMEPAD_ADDED : CREACT_EVENT_GAMEPAD_REMOVED;
        out->data.gamepad.device_id = uint32_t(d.which);
        out->data.gamepad.button = CREACT_GAMEPAD_BUTTON_INVALID;
        out->data.gamepad.axis = CREACT_GAMEPAD_AXIS_INVALID;

        return true;
    }

    bool isWindowEvent(Uint32 sdlType) {
        return sdlType >= SDL_EVENT_WINDOW_FIRST && sdlType <= SDL_EVENT_WINDOW_LAST;
    }

    bool fillWindow(Uint32 sdlType, const SDL_WindowEvent &win, creact_event *out) {
        out->type = windowTypeFor(sdlType);
        if (out->type == CREACT_EVENT_NONE) return false;

        out->surface_id = win.windowID;

        return true;
    }

    bool fillApp(Uint32 sdlType, creact_event *out) {
        out->type = appTypeFor(sdlType);

        return out->type != CREACT_EVENT_NONE;
    }
}
