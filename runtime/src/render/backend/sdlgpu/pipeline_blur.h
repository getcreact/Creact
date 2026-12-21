#ifndef CREACT_RENDER_BACKEND_SDLGPU_PIPELINE_BLUR_H
#define CREACT_RENDER_BACKEND_SDLGPU_PIPELINE_BLUR_H

#include "render/backend/sdlgpu/lazy_pipeline_state.h"
#include "render/backend/sdlgpu/pipeline_instanced.h"
#include "render/backend/sdlgpu/pipeline_state.h"

#include <SDL3/SDL_gpu.h>

#include <cstdint>

namespace creact {
    class BlurPipeline {
    public:
        static constexpr uint32_t kTargetFormat = SDL_GPU_TEXTUREFORMAT_R16G16B16A16_FLOAT;

        BlurPipeline() = default;

        ~BlurPipeline();

        BlurPipeline(const BlurPipeline &) = delete;

        BlurPipeline &operator=(const BlurPipeline &) = delete;

        bool init(const PipelineSource &source);

        bool ensureBuilt();

        void shutdown();

        bool available() const { return state_.available(); }

        bool ready() const { return state_.built(); }

        bool ensureRenderTargets(int w, int h);

        SDL_GPUTexture *rtA() const { return rtA_; }

        SDL_GPUTexture *rtB() const { return rtB_; }

        int rtWidth() const { return rtW_; }

        int rtHeight() const { return rtH_; }

        void drawBlur(SDL_GPURenderPass *pass, SDL_GPUCommandBuffer *cmd, SDL_GPUTexture *src, float dirX, float dirY,
                      float stepPx);

        void drawBlit(SDL_GPURenderPass *pass, SDL_GPUCommandBuffer *cmd, SDL_GPUTexture *src,
                      const float (&uvRect)[4]);

    private:
        bool build();

        bool createPipelines();

        void releaseShaders();

        void releaseGpuObjects();

        void releaseRenderTargets();

        void bindSource(SDL_GPURenderPass *pass, SDL_GPUGraphicsPipeline *pipeline, SDL_GPUTexture *src);

        SDL_GPUDevice *device_ = nullptr;
        uint32_t targetFormat_ = 0;
        PipelineShaders blurShaders_;
        PipelineShaders blitShaders_;
        SDL_GPUGraphicsPipeline *blur_ = nullptr;
        SDL_GPUGraphicsPipeline *blit_ = nullptr;
        SDL_GPUSampler *sampler_ = nullptr;
        SDL_GPUTexture *rtA_ = nullptr;
        SDL_GPUTexture *rtB_ = nullptr;
        int rtW_ = 0;
        int rtH_ = 0;
        LazyPipelineState state_;
    };
}

#endif
