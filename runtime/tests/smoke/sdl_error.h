#ifndef CREACT_SMOKE_SDL_ERROR_H
#define CREACT_SMOKE_SDL_ERROR_H

#include <SDL3/SDL.h>

namespace creact::smoke {
    inline const char *sdlErrorOr(const char *fallback) {
        const char *err = SDL_GetError();

        return (err && *err) ? err : fallback;
    }
}

#endif
