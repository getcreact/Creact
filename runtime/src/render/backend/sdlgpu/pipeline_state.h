#ifndef CREACT_RENDER_BACKEND_SDLGPU_PIPELINE_STATE_H
#define CREACT_RENDER_BACKEND_SDLGPU_PIPELINE_STATE_H

#include "render/style/blend_mode.h"

#include <SDL3/SDL_gpu.h>

namespace creact {
    struct PipelineShaders {
        SDL_GPUShader *vertex = nullptr;
        SDL_GPUShader *fragment = nullptr;

        bool complete() const { return vertex && fragment; }

        void release(SDL_GPUDevice *device);
    };

    SDL_GPUGraphicsPipeline *createPipeline(SDL_GPUDevice *device, const PipelineShaders &shaders,
                                            uint32_t targetFormat, bool premultipliedBlend,
                                            const SDL_GPUVertexInputState &vertexInput,
                                            BlendMode mode = BlendMode::Normal);

    SDL_GPUSampler *createLinearClampSampler(SDL_GPUDevice *device);
}

#endif
