#ifndef CREACT_RENDER_BACKEND_SDLGPU_INSTANCE_BUFFER_H
#define CREACT_RENDER_BACKEND_SDLGPU_INSTANCE_BUFFER_H

#include <SDL3/SDL_gpu.h>

#include <cstddef>
#include <cstdint>

namespace creact {
    class InstanceBuffer {
    public:
        InstanceBuffer(const char *name, uint32_t stride, uint32_t initialCapacity);

        void release(SDL_GPUDevice *device);

        bool upload(SDL_GPUDevice *device, SDL_GPUCommandBuffer *cmd, const void *instances, size_t count);

        bool holds(size_t first, size_t count) const { return first + count <= uploaded_; }

        SDL_GPUBuffer *buffer() const { return buffer_; }

    private:
        bool reserve(SDL_GPUDevice *device, uint32_t needed);

        uint32_t grownCapacity(uint32_t needed) const;

        const char *name_;
        uint32_t stride_;
        uint32_t initialCapacity_;
        SDL_GPUBuffer *buffer_ = nullptr;
        SDL_GPUTransferBuffer *staging_ = nullptr;
        uint32_t capacity_ = 0;
        size_t uploaded_ = 0;
    };
}

#endif
