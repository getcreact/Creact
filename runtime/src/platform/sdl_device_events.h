#ifndef CREACT_PLATFORM_SDL_DEVICE_EVENTS_H
#define CREACT_PLATFORM_SDL_DEVICE_EVENTS_H

#include "creact/creact_event.h"

#include <SDL3/SDL_events.h>

namespace creact {
    bool fillGamepadButton(Uint32 sdlType, const SDL_GamepadButtonEvent &b, creact_event *out);

    bool fillGamepadAxis(const SDL_GamepadAxisEvent &a, creact_event *out);

    bool fillGamepadDevice(Uint32 sdlType, const SDL_GamepadDeviceEvent &d, creact_event *out);

    bool isWindowEvent(Uint32 sdlType);

    bool fillWindow(Uint32 sdlType, const SDL_WindowEvent &win, creact_event *out);

    bool fillApp(Uint32 sdlType, creact_event *out);
}

#endif
