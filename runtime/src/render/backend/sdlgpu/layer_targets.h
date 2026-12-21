#ifndef CREACT_RENDER_BACKEND_SDLGPU_LAYER_TARGETS_H
#define CREACT_RENDER_BACKEND_SDLGPU_LAYER_TARGETS_H

#include "render/backend/layer_pool.h"

#include <SDL3/SDL_gpu.h>

#include <cstdint>

namespace creact {
    class SdlGpuLayerTargets {
    public:
        SdlGpuLayerTargets() = default;

        ~SdlGpuLayerTargets();

        SdlGpuLayerTargets(const SdlGpuLayerTargets &) = delete;

        SdlGpuLayerTargets &operator=(const SdlGpuLayerTargets &) = delete;

        void attach(SDL_GPUDevice *device, uint32_t format);

        void release();

        SDL_GPUTexture *acquire(int width, int height);

        void giveBack(SDL_GPUTexture *texture);

        void endFrame();

    private:
        SDL_GPUTexture *create(int width, int height);

        void destroy(SDL_GPUTexture *texture, int width, int height);

        SDL_GPUDevice *device_ = nullptr;
        uint32_t format_ = 0;
        LayerPool<SDL_GPUTexture *> pool_;
    };
}

#endif
