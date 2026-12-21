#ifndef CREACT_TESTS_UNIT_HEADLESS_GPU_DEVICE_H
#define CREACT_TESTS_UNIT_HEADLESS_GPU_DEVICE_H

#include <SDL3/SDL.h>

namespace creact::test {
    class HeadlessGpuDevice {
    public:
        HeadlessGpuDevice() {
            videoReady_ = SDL_InitSubSystem(SDL_INIT_VIDEO);
            if (videoReady_) device_ = SDL_CreateGPUDevice(kFormats, false, nullptr);
        }

        ~HeadlessGpuDevice() {
            if (device_) SDL_DestroyGPUDevice(device_);

            if (videoReady_) SDL_QuitSubSystem(SDL_INIT_VIDEO);
        }

        HeadlessGpuDevice(const HeadlessGpuDevice &) = delete;

        HeadlessGpuDevice &operator=(const HeadlessGpuDevice &) = delete;

        SDL_GPUDevice *device() const { return device_; }

    private:
        static constexpr SDL_GPUShaderFormat kFormats = SDL_GPU_SHADERFORMAT_SPIRV | SDL_GPU_SHADERFORMAT_DXIL |
                                                        SDL_GPU_SHADERFORMAT_MSL;

        bool videoReady_ = false;
        SDL_GPUDevice *device_ = nullptr;
    };
}

#endif
