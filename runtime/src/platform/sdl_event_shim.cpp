#include "creact/creact_sdl.h"

#include "platform/sdl_device_events.h"
#include "platform/sdl_key_events.h"
#include "platform/sdl_pointer_events.h"

#include <SDL3/SDL.h>

#include <cstring>

namespace {
    using namespace creact;

    bool translate(const SDL_Event &ev, float scale, creact_event *out) {
        switch (ev.type) {
            case SDL_EVENT_MOUSE_MOTION: return fillMouseMotion(ev.motion, scale, out);
            case SDL_EVENT_MOUSE_BUTTON_DOWN:
            case SDL_EVENT_MOUSE_BUTTON_UP: return fillMouseButton(ev.type, ev.button, scale, out);
            case SDL_EVENT_MOUSE_WHEEL: return fillMouseWheel(ev.wheel, scale, out);
            case SDL_EVENT_WINDOW_MOUSE_ENTER: return fillPointerCrossing(CREACT_EVENT_POINTER_ENTER, ev.window, out);
            case SDL_EVENT_WINDOW_MOUSE_LEAVE: return fillPointerCrossing(CREACT_EVENT_POINTER_LEAVE, ev.window, out);
            case SDL_EVENT_FINGER_DOWN:
            case SDL_EVENT_FINGER_UP:
            case SDL_EVENT_FINGER_MOTION:
            case SDL_EVENT_FINGER_CANCELED: return fillTouch(ev.type, ev.tfinger, out);
            case SDL_EVENT_KEY_DOWN:
            case SDL_EVENT_KEY_UP: return fillKey(ev.type, ev.key, out);
            case SDL_EVENT_TEXT_INPUT: fillTextInputChunk(ev.text, ev.text.text, out); return true;
            case SDL_EVENT_TEXT_EDITING: return fillTextEditing(ev.edit, out);
            case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
            case SDL_EVENT_GAMEPAD_BUTTON_UP: return fillGamepadButton(ev.type, ev.gbutton, out);
            case SDL_EVENT_GAMEPAD_AXIS_MOTION: return fillGamepadAxis(ev.gaxis, out);
            case SDL_EVENT_GAMEPAD_ADDED:
            case SDL_EVENT_GAMEPAD_REMOVED: return fillGamepadDevice(ev.type, ev.gdevice, out);
            default:
                if (isWindowEvent(ev.type)) return fillWindow(ev.type, ev.window, out);

                return fillApp(ev.type, out);
        }
    }

    void resetEvent(const SDL_Event &ev, creact_event *out) {
        std::memset(out, 0, sizeof(*out));
        out->type = CREACT_EVENT_NONE;
        out->timestamp_ns = ev.common.timestamp;
    }

    size_t splitTextInput(const SDL_Event &ev, creact_event *out, size_t capacity) {
        const char *rest = ev.text.text ? ev.text.text : "";
        size_t written = 0;
        do {
            resetEvent(ev, &out[written]);
            rest = fillTextInputChunk(ev.text, rest, &out[written]);
            ++written;
        } while (*rest && written < capacity);

        return written;
    }
}

extern "C" {
bool creact_event_from_sdl(const SDL_Event *ev, float pointer_scale, creact_event *out) {
    if (!ev || !out) return false;

    resetEvent(*ev, out);

    return translate(*ev, pointer_scale > 0.0f ? pointer_scale : 1.0f, out);
}

size_t creact_events_from_sdl(const SDL_Event *ev, float pointer_scale, creact_event *out, size_t capacity) {
    if (!ev || !out || capacity == 0) return 0;

    if (ev->type == SDL_EVENT_TEXT_INPUT) return splitTextInput(*ev, out, capacity);

    return creact_event_from_sdl(ev, pointer_scale, out) ? 1 : 0;
}
}
