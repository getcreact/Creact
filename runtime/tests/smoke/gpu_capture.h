#ifndef CREACT_SMOKE_GPU_CAPTURE_H
#define CREACT_SMOKE_GPU_CAPTURE_H

#include "backend_types.h"

#include <creact/creact.hpp>

#include <SDL3/SDL.h>

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace creact::smoke {
    struct GpuCapture {
        SDL_GPUDevice *device = nullptr;
        SDL_GPUTexture *color = nullptr;
        SDL_GPUTransferBuffer *download = nullptr;

        GpuCapture() = default;

        ~GpuCapture();

        GpuCapture(const GpuCapture &) = delete;

        GpuCapture &operator=(const GpuCapture &) = delete;
    };

    int acquireGpu(const SmokeBackend &backend, const std::string &assetsRoot, GpuCapture &capture);

    std::optional<std::vector<uint8_t>> renderAndRead(Host &host, const GpuCapture &capture);
}

#endif
