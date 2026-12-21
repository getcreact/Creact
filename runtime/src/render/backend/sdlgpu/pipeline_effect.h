#ifndef CREACT_RENDER_BACKEND_SDLGPU_PIPELINE_EFFECT_H
#define CREACT_RENDER_BACKEND_SDLGPU_PIPELINE_EFFECT_H

#include "render/backend/effect_uniforms.h"
#include "render/backend/sdlgpu/lazy_pipeline_state.h"
#include "render/backend/sdlgpu/pipeline_instanced.h"
#include "render/backend/sdlgpu/pipeline_state.h"

#include <SDL3/SDL_gpu.h>

namespace creact {
    class EffectPipeline {
    public:
        EffectPipeline() = default;

        ~EffectPipeline();

        EffectPipeline(const EffectPipeline &) = delete;

        EffectPipeline &operator=(const EffectPipeline &) = delete;

        bool init(const PipelineSource &source);

        bool ensureBuilt(SDL_GPUSampler *sampler);

        void shutdown();

        bool available() const { return state_.available(); }

        bool ready() const { return state_.built(); }

        void draw(SDL_GPURenderPass *pass, SDL_GPUCommandBuffer *cmd, const EffectUniforms &u, SDL_GPUTexture *src,
                  SDL_GPUTexture *backdrop, bool opaque, BlendMode fixedBlend = BlendMode::Normal);

    private:
        bool build();

        bool createPipelines();

        void releaseGpuObjects();

        SDL_GPUDevice *device_ = nullptr;
        uint32_t targetFormat_ = 0;
        PipelineShaders shaders_;
        SDL_GPUGraphicsPipeline *opaque_ = nullptr;
        SDL_GPUGraphicsPipeline *blended_[kFixedFunctionBlendModeCount] = {};
        SDL_GPUSampler *sampler_ = nullptr;
        LazyPipelineState state_;
    };
}

#endif
