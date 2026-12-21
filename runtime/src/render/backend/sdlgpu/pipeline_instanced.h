#ifndef CREACT_RENDER_BACKEND_SDLGPU_PIPELINE_INSTANCED_H
#define CREACT_RENDER_BACKEND_SDLGPU_PIPELINE_INSTANCED_H

#include "render/backend/draw/draw_instances.h"
#include "render/backend/sdlgpu/instance_buffer.h"
#include "render/backend/sdlgpu/lazy_pipeline_state.h"
#include "render/backend/sdlgpu/pipeline_state.h"
#include "render/style/blend_mode.h"

#include <SDL3/SDL_gpu.h>

#include <cstddef>
#include <cstdint>
#include <span>

namespace creact {
    class IAssetSource;

    struct InstancedPipelineDesc {
        const char *shaderStem = nullptr;
        uint32_t instanceSize = 0;
        uint32_t numSamplers = 0;
        uint32_t initialCapacity = 0;
        bool blendModes = false;
        uint32_t fragmentUniforms = 1;
    };

    inline constexpr InstancedPipelineDesc kBoxPipelineDesc{
        .shaderStem = "box", .instanceSize = sizeof(BoxInstance), .initialCapacity = 64, .fragmentUniforms = 2
    };
    inline constexpr InstancedPipelineDesc kTextPipelineDesc{"text", sizeof(TextInstance), 2, 64};
    inline constexpr InstancedPipelineDesc kImagePipelineDesc{"image", sizeof(ImageInstance), 1, 32, true};
    inline constexpr InstancedPipelineDesc kImageShadowPipelineDesc{"image", sizeof(ImageInstance), 1, 32};

    struct PipelineSource {
        SDL_GPUDevice *device = nullptr;
        uint32_t targetFormat = 0;
        const char *assetsRoot = nullptr;
        IAssetSource *assets = nullptr;
    };

    class InstancedPipeline {
    public:
        explicit InstancedPipeline(const InstancedPipelineDesc &desc);

        ~InstancedPipeline();

        InstancedPipeline(const InstancedPipeline &) = delete;

        InstancedPipeline &operator=(const InstancedPipeline &) = delete;

        bool init(const PipelineSource &source);

        bool ensureBuilt();

        void shutdown();

        bool available() const { return state_.available(); }

        bool ready() const { return state_.built(); }

        template<typename Instance>
        void uploadInstances(SDL_GPUCommandBuffer *cmd, const Instance *instances, size_t count) {
            static_assert(sizeof(Instance) % kInstanceAttributeBytes == 0);
            if (sizeof(Instance) != desc_.instanceSize) return;

            uploadInstanceBytes(cmd, instances, count);
        }

        void submit(SDL_GPURenderPass *pass, size_t firstInstance, size_t count);

        void submit(SDL_GPURenderPass *pass, SDL_GPUTexture *texture, SDL_GPUSampler *sampler, size_t firstInstance,
                    size_t count, BlendMode blend = BlendMode::Normal);

        void submit(SDL_GPURenderPass *pass, std::span<const SDL_GPUTextureSamplerBinding> samplers,
                    size_t firstInstance, size_t count, BlendMode blend = BlendMode::Normal);

    private:
        bool build();

        bool createPipelines();

        bool createQuadBuffers();

        void releaseGpuObjects();

        void uploadInstanceBytes(SDL_GPUCommandBuffer *cmd, const void *instances, size_t count);

        InstancedPipelineDesc desc_;
        SDL_GPUDevice *device_ = nullptr;
        uint32_t targetFormat_ = 0;
        PipelineShaders shaders_;
        SDL_GPUGraphicsPipeline *pipelines_[kFixedFunctionBlendModeCount] = {};
        SDL_GPUBuffer *quadVertices_ = nullptr;
        SDL_GPUBuffer *quadIndices_ = nullptr;
        InstanceBuffer instances_;
        LazyPipelineState state_;
    };
}

#endif
