#include "render/backend/sdlgpu/instance_buffer.h"

#include "diagnostics/log.h"

#include <SDL3/SDL.h>

#include <cstring>

namespace creact {
    InstanceBuffer::InstanceBuffer(const char *name, uint32_t stride, uint32_t initialCapacity)
        : name_(name), stride_(stride), initialCapacity_(initialCapacity) {
    }

    void InstanceBuffer::release(SDL_GPUDevice *device) {
        if (device && buffer_) SDL_ReleaseGPUBuffer(device, buffer_);

        if (device && staging_) SDL_ReleaseGPUTransferBuffer(device, staging_);

        buffer_ = nullptr;
        staging_ = nullptr;
        capacity_ = 0;
        uploaded_ = 0;
    }

    uint32_t InstanceBuffer::grownCapacity(uint32_t needed) const {
        const uint32_t limit = SDL_MAX_UINT32 / stride_;
        uint32_t capacity = capacity_ ? capacity_ : initialCapacity_;
        if (capacity == 0) capacity = 1;

        while (capacity < needed) capacity = (capacity > limit / 2) ? limit : capacity * 2;

        return capacity;
    }

    bool InstanceBuffer::reserve(SDL_GPUDevice *device, uint32_t needed) {
        if (needed <= capacity_) return true;

        if (needed > SDL_MAX_UINT32 / stride_) {
            CREACT_LOG_ERROR("%s pipeline: %u instances exceeds the addressable limit", name_, needed);

            return false;
        }

        const uint32_t capacity = grownCapacity(needed);
        SDL_GPUBufferCreateInfo info{};
        info.usage = SDL_GPU_BUFFERUSAGE_VERTEX;
        info.size = capacity * stride_;
        SDL_GPUBuffer *buffer = SDL_CreateGPUBuffer(device, &info);
        SDL_GPUTransferBufferCreateInfo stagingInfo{};
        stagingInfo.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
        stagingInfo.size = capacity * stride_;
        SDL_GPUTransferBuffer *staging = buffer ? SDL_CreateGPUTransferBuffer(device, &stagingInfo) : nullptr;
        if (!staging) {
            CREACT_LOG_ERROR("%s pipeline: instance buffer growth failed: %s", name_, SDL_GetError());
            if (buffer) SDL_ReleaseGPUBuffer(device, buffer);

            return false;
        }

        release(device);
        buffer_ = buffer;
        staging_ = staging;
        capacity_ = capacity;

        return true;
    }

    bool InstanceBuffer::upload(SDL_GPUDevice *device, SDL_GPUCommandBuffer *cmd, const void *instances, size_t count) {
        uploaded_ = 0;
        if (count > SDL_MAX_UINT32 || !reserve(device, uint32_t(count))) return false;

        const Uint32 bytes = Uint32(count) * stride_;
        void *mapped = SDL_MapGPUTransferBuffer(device, staging_, true);
        if (!mapped) {
            CREACT_LOG_ERROR("%s pipeline: SDL_MapGPUTransferBuffer: %s", name_, SDL_GetError());

            return false;
        }

        std::memcpy(mapped, instances, bytes);
        SDL_UnmapGPUTransferBuffer(device, staging_);
        SDL_GPUCopyPass *pass = SDL_BeginGPUCopyPass(cmd);
        if (!pass) return false;

        SDL_GPUTransferBufferLocation src{};
        src.transfer_buffer = staging_;
        SDL_GPUBufferRegion dst{};
        dst.buffer = buffer_;
        dst.size = bytes;
        SDL_UploadToGPUBuffer(pass, &src, &dst, true);
        SDL_EndGPUCopyPass(pass);
        uploaded_ = count;

        return true;
    }
}
