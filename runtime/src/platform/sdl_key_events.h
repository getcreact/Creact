#ifndef CREACT_PLATFORM_SDL_KEY_EVENTS_H
#define CREACT_PLATFORM_SDL_KEY_EVENTS_H

#include "creact/creact_event.h"

#include <SDL3/SDL_events.h>

#include <cstdint>

namespace creact {
    uint16_t modsFromSDL(SDL_Keymod mod);

    uint16_t currentMods();

    bool fillKey(Uint32 sdlType, const SDL_KeyboardEvent &k, creact_event *out);

    const char *fillTextInputChunk(const SDL_TextInputEvent &t, const char *chunk, creact_event *out);

    bool fillTextEditing(const SDL_TextEditingEvent &e, creact_event *out);
}

#endif
