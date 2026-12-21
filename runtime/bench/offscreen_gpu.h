#ifndef CREACT_BENCH_OFFSCREEN_GPU_H
#define CREACT_BENCH_OFFSCREEN_GPU_H

#include <SDL3/SDL.h>

#include <filesystem>
#include <string>

namespace creact::bench {
    inline constexpr int kTargetWidth = 1280;
    inline constexpr int kTargetHeight = 720;

    SDL_GPUShaderFormat shaderFormatsIn(const std::filesystem::path &shadersDir);

    class OffscreenGpu {
    public:
        OffscreenGpu() = default;

        ~OffscreenGpu();

        OffscreenGpu(const OffscreenGpu &) = delete;

        OffscreenGpu &operator=(const OffscreenGpu &) = delete;

        bool open(SDL_GPUShaderFormat formats, const std::string &driver, std::string *error);

        SDL_GPUCommandBuffer *beginFrame();

        bool submitAndWait(SDL_GPUCommandBuffer *cmd);

        bool renderEmptyFrames(int count);

        SDL_GPUDevice *device() const { return device_; }

        SDL_GPUTexture *target() const { return target_; }

        std::string driverName() const;

    private:
        SDL_GPUDevice *device_ = nullptr;
        SDL_GPUTexture *target_ = nullptr;
    };
}

#endif
