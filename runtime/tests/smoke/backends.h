#ifndef CREACT_SMOKE_BACKENDS_H
#define CREACT_SMOKE_BACKENDS_H

#include "backend_types.h"

#include <creact/creact.hpp>

#include <SDL3/SDL.h>

#include <cstdio>
#include <string>

namespace creact::smoke {
    std::string backendNameList();

    void printBackends(std::FILE *out);

    int listBackends();

    const SmokeBackend *resolveBackend(const std::string &requested, std::string *error);

    bool openBackend(const SmokeBackend &backend, BackendContext &ctx, const char *title, int w, int h);

    void closeBackend(const SmokeBackend &backend, BackendContext &ctx);

    void renderFrame(const SmokeBackend &backend, BackendContext &ctx, Host &host);

    void applyBackendToCreateInfo(const SmokeBackend &backend, const BackendContext &ctx, Host::CreateInfo &ci);

    SDL_GPUDevice *createOffscreenDevice(const SmokeBackend &backend, std::string &how);
}

#endif
