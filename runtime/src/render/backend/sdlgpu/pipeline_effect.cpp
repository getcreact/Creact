#include "render/backend/sdlgpu/pipeline_effect.h"

#include "diagnostics/log.h"
#include "render/backend/sdlgpu/shader_loader.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <iterator>

namespace creact {
    namespace {
        constexpr uint32_t kEffectSamplers = 2;

        PipelineShaders loadEffectShaders(const PipelineSource &source) {
            const ShaderRequest v{"effect.vert", ShaderStage::Vertex, 0, 0, source.assetsRoot, source.assets};
            const ShaderRequest f{"effect.frag",   ShaderStage::Fragment, 1,
                                  kEffectSamplers, source.assetsRoot,     source.assets};

            return PipelineShaders{loadShader(source.device, v), loadShader(source.device, f)};
        }
    }

    EffectPipeline::~EffectPipeline() {
        shutdown();
    }

    bool EffectPipeline::init(const PipelineSource &source) {
        shutdown();
        if (!source.device) return false;

        device_ = source.device;
        targetFormat_ = source.targetFormat;
        shaders_ = loadEffectShaders(source);
        if (!shaders_.complete()) shaders_.release(device_);

        state_.shadersLoaded(shaders_.complete());

        return available();
    }

    bool EffectPipeline::ensureBuilt(SDL_GPUSampler *sampler) {
        sampler_ = sampler;

        return state_.ensureBuilt([this] { return build(); });
    }

    bool EffectPipeline::build() {
        const bool built = sampler_ && createPipelines();
        shaders_.release(device_);
        if (built) return true;

        CREACT_LOG_ERROR("EffectPipeline: unavailable (%s); filters, clip-path and blend modes are skipped",
                         SDL_GetError());
        releaseGpuObjects();

        return false;
    }

    bool EffectPipeline::createPipelines() {
        opaque_ = createPipeline(device_, shaders_, targetFormat_, false, SDL_GPUVertexInputState{});
        for (size_t i = 0; i < kFixedFunctionBlendModeCount; ++i) {
            blended_[i] = createPipeline(device_, shaders_, targetFormat_, true, SDL_GPUVertexInputState{},
                                         static_cast<BlendMode>(i));
        }

        return opaque_ && std::all_of(std::begin(blended_), std::end(blended_),
                                      [](const SDL_GPUGraphicsPipeline *p) { return p != nullptr; });
    }

    void EffectPipeline::releaseGpuObjects() {
        if (opaque_) SDL_ReleaseGPUGraphicsPipeline(device_, opaque_);

        for (SDL_GPUGraphicsPipeline *p: blended_) {
            if (p) SDL_ReleaseGPUGraphicsPipeline(device_, p);
        }

        opaque_ = nullptr;
        std::fill(std::begin(blended_), std::end(blended_), nullptr);
    }

    void EffectPipeline::shutdown() {
        if (device_) {
            releaseGpuObjects();
            shaders_.release(device_);
        }

        sampler_ = nullptr;
        state_.reset();
        device_ = nullptr;
    }

    void EffectPipeline::draw(SDL_GPURenderPass *pass, SDL_GPUCommandBuffer *cmd, const EffectUniforms &u,
                              SDL_GPUTexture *src, SDL_GPUTexture *backdrop, bool opaque, BlendMode fixedBlend) {
        if (!ready() || !pass || !src) return;

        SDL_BindGPUGraphicsPipeline(pass, opaque ? opaque_ : blended_[blendModeIndex(fixedBlend)]);
        const SDL_GPUTextureSamplerBinding bindings[kEffectSamplers] = {
            {src, sampler_}, {backdrop ? backdrop : src, sampler_}
        };
        SDL_BindGPUFragmentSamplers(pass, 0, bindings, kEffectSamplers);
        SDL_PushGPUFragmentUniformData(cmd, 0, &u, sizeof(u));
        SDL_DrawGPUPrimitives(pass, 3, 1, 0, 0);
    }
}
