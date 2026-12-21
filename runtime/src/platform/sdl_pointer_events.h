#ifndef CREACT_PLATFORM_SDL_POINTER_EVENTS_H
#define CREACT_PLATFORM_SDL_POINTER_EVENTS_H

#include "creact/creact_event.h"

#include <SDL3/SDL_events.h>

namespace creact {
    bool fillMouseMotion(const SDL_MouseMotionEvent &m, float scale, creact_event *out);

    bool fillMouseButton(Uint32 sdlType, const SDL_MouseButtonEvent &b, float scale, creact_event *out);

    bool fillMouseWheel(const SDL_MouseWheelEvent &w, float scale, creact_event *out);

    bool fillPointerCrossing(creact_event_type type, const SDL_WindowEvent &win, creact_event *out);

    bool fillTouch(Uint32 sdlType, const SDL_TouchFingerEvent &f, creact_event *out);
}

#endif
