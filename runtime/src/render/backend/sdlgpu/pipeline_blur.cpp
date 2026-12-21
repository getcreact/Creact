#include "render/backend/sdlgpu/pipeline_blur.h"

#include "diagnostics/bench_probes.h"
#include "diagnostics/log.h"
#include "render/backend/sdlgpu/shader_loader.h"
#include "render/backend/shadow_geometry.h"

#include <SDL3/SDL.h>

#include <algorithm>

namespace creact {
    namespace {
        struct BlurUniforms {
            float texel[2];
            float dir[2];
            float stepPx;
            float pad[3];
        };

        PipelineShaders loadStage(const PipelineSource &source, const char *vertex, const char *fragment,
                                  uint32_t vertexUniforms, uint32_t fragmentUniforms) {
            const ShaderRequest v{vertex, ShaderStage::Vertex, vertexUniforms, 0, source.assetsRoot, source.assets};
            const ShaderRequest f{fragment, ShaderStage::Fragment, fragmentUniforms,
                                  1,        source.assetsRoot,     source.assets};

            return PipelineShaders{loadShader(source.device, v), loadShader(source.device, f)};
        }

        SDL_GPUTexture *renderTarget(SDL_GPUDevice *device, int w, int h) {
            SDL_GPUTextureCreateInfo info{};
            info.type = SDL_GPU_TEXTURETYPE_2D;
            info.format = static_cast<SDL_GPUTextureFormat>(BlurPipeline::kTargetFormat);
            info.usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER;
            info.width = Uint32(w);
            info.height = Uint32(h);
            info.layer_count_or_depth = 1;
            info.num_levels = 1;
            info.sample_count = SDL_GPU_SAMPLECOUNT_1;

            return SDL_CreateGPUTexture(device, &info);
        }
    }

    BlurPipeline::~BlurPipeline() {
        shutdown();
    }

    bool BlurPipeline::init(const PipelineSource &source) {
        shutdown();
        if (!source.device) return false;

        device_ = source.device;
        targetFormat_ = source.targetFormat;
        blurShaders_ = loadStage(source, "blur.vert", "blur.frag", 0, 1);
        blitShaders_ = loadStage(source, "blit.vert", "blit.frag", 1, 0);
        const bool loaded = blurShaders_.complete() && blitShaders_.complete();
        if (!loaded) {
            releaseShaders();
            CREACT_LOG_INFO("BlurPipeline: shaders unavailable, pipeline disabled");
        }

        state_.shadersLoaded(loaded);

        return available();
    }

    bool BlurPipeline::ensureBuilt() {
        return state_.ensureBuilt([this] { return build(); });
    }

    bool BlurPipeline::build() {
        const bool built = createPipelines();
        releaseShaders();
        if (!built) releaseGpuObjects();

        return built;
    }

    bool BlurPipeline::createPipelines() {
        blur_ = createPipeline(device_, blurShaders_, kTargetFormat, false, SDL_GPUVertexInputState{});
        blit_ = createPipeline(device_, blitShaders_, targetFormat_, true, SDL_GPUVertexInputState{});
        if (!blur_ || !blit_) {
            CREACT_LOG_ERROR("BlurPipeline: SDL_CreateGPUGraphicsPipeline failed: %s", SDL_GetError());

            return false;
        }

        sampler_ = createLinearClampSampler(device_);
        if (!sampler_) CREACT_LOG_ERROR("BlurPipeline: SDL_CreateGPUSampler failed: %s", SDL_GetError());

        return sampler_ != nullptr;
    }

    void BlurPipeline::releaseShaders() {
        blurShaders_.release(device_);
        blitShaders_.release(device_);
    }

    void BlurPipeline::releaseGpuObjects() {
        releaseRenderTargets();
        if (blur_) SDL_ReleaseGPUGraphicsPipeline(device_, blur_);

        if (blit_) SDL_ReleaseGPUGraphicsPipeline(device_, blit_);

        if (sampler_) SDL_ReleaseGPUSampler(device_, sampler_);

        blur_ = nullptr;
        blit_ = nullptr;
        sampler_ = nullptr;
    }

    void BlurPipeline::shutdown() {
        if (device_) {
            releaseGpuObjects();
            releaseShaders();
        }

        state_.reset();
        device_ = nullptr;
    }

    void BlurPipeline::releaseRenderTargets() {
        if (rtA_ && rtB_) CREACT_BENCH_GAUGE(LayerTargets, -2, -int64_t(rtW_) * rtH_ * 16);

        if (rtA_) SDL_ReleaseGPUTexture(device_, rtA_);

        if (rtB_) SDL_ReleaseGPUTexture(device_, rtB_);

        rtA_ = nullptr;
        rtB_ = nullptr;
        rtW_ = 0;
        rtH_ = 0;
    }

    bool BlurPipeline::ensureRenderTargets(int w, int h) {
        if (!ready() || w <= 0 || h <= 0) return false;

        const int targetW = shadowTargetExtent(w);
        const int targetH = shadowTargetExtent(h);
        if (targetW == rtW_ && targetH == rtH_ && rtA_ && rtB_) return true;

        releaseRenderTargets();
        rtA_ = renderTarget(device_, targetW, targetH);
        rtB_ = renderTarget(device_, targetW, targetH);
        if (!rtA_ || !rtB_) {
            CREACT_LOG_ERROR("BlurPipeline: SDL_CreateGPUTexture failed: %s", SDL_GetError());
            releaseRenderTargets();

            return false;
        }

        rtW_ = targetW;
        rtH_ = targetH;
        CREACT_BENCH_GAUGE(LayerTargets, 2, int64_t(rtW_) * rtH_ * 16);

        return true;
    }

    void BlurPipeline::bindSource(SDL_GPURenderPass *pass, SDL_GPUGraphicsPipeline *pipeline, SDL_GPUTexture *src) {
        SDL_BindGPUGraphicsPipeline(pass, pipeline);
        const SDL_GPUTextureSamplerBinding binding{src, sampler_};
        SDL_BindGPUFragmentSamplers(pass, 0, &binding, 1);
    }

    void BlurPipeline::drawBlur(SDL_GPURenderPass *pass, SDL_GPUCommandBuffer *cmd, SDL_GPUTexture *src, float dirX,
                                float dirY, float stepPx) {
        if (!ready() || !pass || !cmd || !src) return;

        bindSource(pass, blur_, src);
        BlurUniforms u{};
        u.texel[0] = 1.0f / float(std::max(rtW_, 1));
        u.texel[1] = 1.0f / float(std::max(rtH_, 1));
        u.dir[0] = dirX;
        u.dir[1] = dirY;
        u.stepPx = stepPx;
        SDL_PushGPUFragmentUniformData(cmd, 0, &u, sizeof(u));
        SDL_DrawGPUPrimitives(pass, 3, 1, 0, 0);
    }

    void BlurPipeline::drawBlit(SDL_GPURenderPass *pass, SDL_GPUCommandBuffer *cmd, SDL_GPUTexture *src,
                                const float (&uvRect)[4]) {
        if (!ready() || !pass || !cmd || !src) return;

        bindSource(pass, blit_, src);
        SDL_PushGPUVertexUniformData(cmd, 0, uvRect, sizeof(uvRect));
        SDL_DrawGPUPrimitives(pass, 3, 1, 0, 0);
    }
}
