#ifndef CREACT_RENDER_BACKEND_SDLGPU_GPU_BUFFER_UPLOAD_H
#define CREACT_RENDER_BACKEND_SDLGPU_GPU_BUFFER_UPLOAD_H

#include <cstdint>

typedef struct SDL_GPUDevice SDL_GPUDevice;
typedef struct SDL_GPUBuffer SDL_GPUBuffer;

namespace creact {
    SDL_GPUBuffer *createFilledBuffer(SDL_GPUDevice *device, uint32_t usage, const void *data, uint32_t bytes);
}

#endif
