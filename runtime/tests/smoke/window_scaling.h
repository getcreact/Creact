#ifndef CREACT_SMOKE_WINDOW_SCALING_H
#define CREACT_SMOKE_WINDOW_SCALING_H

#include "backend_types.h"
#include "scale.h"

#include <creact/creact.hpp>

#include <SDL3/SDL.h>

namespace creact::smoke {
    float windowPixelDensity(SDL_Window *window);

    float applyViewport(Host &host, BackendContext &ctx, const SmokeBackend &backend, const char *reason);

    float applyScale(Host &host, BackendContext &ctx, const SmokeBackend &backend, float requested, const char *reason);

    void snapWindowToAspect(BackendContext &ctx);

    WindowGeometry startupGeometry(float requestedScale);
}

#endif
