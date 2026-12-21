#include "render/backend/sdlgpu/gpu_buffer_upload.h"

#include <SDL3/SDL.h>

#include <cstring>

namespace creact {
    namespace {
        SDL_GPUTransferBuffer *stagedCopy(SDL_GPUDevice *device, const void *data, Uint32 bytes) {
            SDL_GPUTransferBufferCreateInfo info{};
            info.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
            info.size = bytes;
            SDL_GPUTransferBuffer *staging = SDL_CreateGPUTransferBuffer(device, &info);
            void *mapped = staging ? SDL_MapGPUTransferBuffer(device, staging, false) : nullptr;
            if (!mapped) {
                if (staging) SDL_ReleaseGPUTransferBuffer(device, staging);

                return nullptr;
            }

            std::memcpy(mapped, data, bytes);
            SDL_UnmapGPUTransferBuffer(device, staging);

            return staging;
        }

        bool submitCopy(SDL_GPUDevice *device, SDL_GPUTransferBuffer *staging, SDL_GPUBuffer *dst, Uint32 bytes) {
            SDL_GPUCommandBuffer *cmd = SDL_AcquireGPUCommandBuffer(device);
            if (!cmd) return false;

            SDL_GPUCopyPass *pass = SDL_BeginGPUCopyPass(cmd);
            if (pass) {
                SDL_GPUTransferBufferLocation src{};
                src.transfer_buffer = staging;
                SDL_GPUBufferRegion region{};
                region.buffer = dst;
                region.size = bytes;
                SDL_UploadToGPUBuffer(pass, &src, &region, false);
                SDL_EndGPUCopyPass(pass);
            }

            return SDL_SubmitGPUCommandBuffer(cmd) && pass;
        }
    }

    SDL_GPUBuffer *createFilledBuffer(SDL_GPUDevice *device, uint32_t usage, const void *data, uint32_t bytes) {
        SDL_GPUBufferCreateInfo info{};
        info.usage = usage;
        info.size = bytes;
        SDL_GPUBuffer *buffer = SDL_CreateGPUBuffer(device, &info);
        if (!buffer) return nullptr;

        SDL_GPUTransferBuffer *staging = stagedCopy(device, data, bytes);
        const bool copied = staging && submitCopy(device, staging, buffer, bytes);
        if (staging) SDL_ReleaseGPUTransferBuffer(device, staging);

        if (copied) return buffer;

        SDL_ReleaseGPUBuffer(device, buffer);

        return nullptr;
    }
}
