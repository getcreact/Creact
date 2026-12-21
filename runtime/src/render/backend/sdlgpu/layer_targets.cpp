#include "render/backend/sdlgpu/layer_targets.h"

#include "diagnostics/bench_probes.h"
#include "diagnostics/log.h"

#include <SDL3/SDL.h>

namespace creact {
    SdlGpuLayerTargets::~SdlGpuLayerTargets() {
        release();
    }

    void SdlGpuLayerTargets::attach(SDL_GPUDevice *device, uint32_t format) {
        release();
        device_ = device;
        format_ = format;
    }

    void SdlGpuLayerTargets::release() {
        pool_.clear([this](SDL_GPUTexture *texture, int w, int h) { destroy(texture, w, h); });
    }

    SDL_GPUTexture *SdlGpuLayerTargets::acquire(int width, int height) {
        if (!device_) return nullptr;

        return pool_.acquire(width, height, [this](int w, int h) { return create(w, h); });
    }

    void SdlGpuLayerTargets::giveBack(SDL_GPUTexture *texture) {
        if (texture) pool_.release(texture);
    }

    void SdlGpuLayerTargets::endFrame() {
        pool_.endFrame([this](SDL_GPUTexture *texture, int w, int h) { destroy(texture, w, h); });
    }

    SDL_GPUTexture *SdlGpuLayerTargets::create(int width, int height) {
        SDL_GPUTextureCreateInfo info{};
        info.type = SDL_GPU_TEXTURETYPE_2D;
        info.format = static_cast<SDL_GPUTextureFormat>(format_);
        info.usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER;
        info.width = Uint32(width);
        info.height = Uint32(height);
        info.layer_count_or_depth = 1;
        info.num_levels = 1;
        info.sample_count = SDL_GPU_SAMPLECOUNT_1;
        SDL_GPUTexture *texture = SDL_CreateGPUTexture(device_, &info);
        if (!texture) {
            CREACT_LOG_ERROR("Renderer: offscreen layer target %dx%d: %s", width, height, SDL_GetError());

            return nullptr;
        }

        CREACT_BENCH_GAUGE(LayerTargets, 1, int64_t(width) * height * 4);

        return texture;
    }

    void SdlGpuLayerTargets::destroy(SDL_GPUTexture *texture, int width, int height) {
        if (!device_ || !texture) return;

        SDL_ReleaseGPUTexture(device_, texture);
        CREACT_BENCH_GAUGE(LayerTargets, -1, -int64_t(width) * height * 4);
    }
}
