#include "offscreen_gpu.h"

#include <array>
#include <utility>

namespace creact::bench {
    namespace {
        constexpr std::array<std::pair<const char *, SDL_GPUShaderFormat>, 4> kBlobFormats{{
            {".spv", SDL_GPU_SHADERFORMAT_SPIRV},
            {".dxil", SDL_GPU_SHADERFORMAT_DXIL},
            {".dxbc", SDL_GPU_SHADERFORMAT_DXBC},
            {".msl", SDL_GPU_SHADERFORMAT_MSL},
        }};

        SDL_GPUShaderFormat formatOf(const std::filesystem::path &file) {
            for (const auto &[extension, format]: kBlobFormats) {
                if (file.extension() == extension) return format;
            }

            return SDL_GPU_SHADERFORMAT_INVALID;
        }

        SDL_GPUTexture *createTarget(SDL_GPUDevice *device) {
            SDL_GPUTextureCreateInfo info{};
            info.type = SDL_GPU_TEXTURETYPE_2D;
            info.format = SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM;
            info.usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER;
            info.width = kTargetWidth;
            info.height = kTargetHeight;
            info.layer_count_or_depth = 1;
            info.num_levels = 1;
            info.sample_count = SDL_GPU_SAMPLECOUNT_1;

            return SDL_CreateGPUTexture(device, &info);
        }

        void clearTarget(SDL_GPUCommandBuffer *cmd, SDL_GPUTexture *target) {
            SDL_GPUColorTargetInfo info{};
            info.texture = target;
            info.clear_color = {0.0f, 0.0f, 0.0f, 1.0f};
            info.load_op = SDL_GPU_LOADOP_CLEAR;
            info.store_op = SDL_GPU_STOREOP_STORE;
            SDL_EndGPURenderPass(SDL_BeginGPURenderPass(cmd, &info, 1, nullptr));
        }
    }

    SDL_GPUShaderFormat shaderFormatsIn(const std::filesystem::path &shadersDir) {
        std::error_code ec;
        SDL_GPUShaderFormat formats = SDL_GPU_SHADERFORMAT_INVALID;
        for (const auto &entry: std::filesystem::directory_iterator(shadersDir, ec)) formats |= formatOf(entry.path());

        return formats;
    }

    OffscreenGpu::~OffscreenGpu() {
        if (target_) SDL_ReleaseGPUTexture(device_, target_);

        if (device_) SDL_DestroyGPUDevice(device_);
    }

    bool OffscreenGpu::open(SDL_GPUShaderFormat formats, const std::string &driver, std::string *error) {
        device_ = SDL_CreateGPUDevice(formats, false, driver.empty() ? nullptr : driver.c_str());
        if (device_) target_ = createTarget(device_);

        if (target_) return true;

        if (error) *error = SDL_GetError();

        return false;
    }

    SDL_GPUCommandBuffer *OffscreenGpu::beginFrame() {
        SDL_GPUCommandBuffer *cmd = SDL_AcquireGPUCommandBuffer(device_);
        if (cmd) clearTarget(cmd, target_);

        return cmd;
    }

    bool OffscreenGpu::submitAndWait(SDL_GPUCommandBuffer *cmd) {
        SDL_GPUFence *fence = SDL_SubmitGPUCommandBufferAndAcquireFence(cmd);
        if (!fence) return false;

        SDL_WaitForGPUFences(device_, true, &fence, 1);
        SDL_ReleaseGPUFence(device_, fence);

        return true;
    }

    bool OffscreenGpu::renderEmptyFrames(int count) {
        for (int frame = 0; frame < count; ++frame) {
            SDL_GPUCommandBuffer *cmd = beginFrame();
            if (!cmd || !submitAndWait(cmd)) return false;
        }

        return true;
    }

    std::string OffscreenGpu::driverName() const {
        const char *name = device_ ? SDL_GetGPUDeviceDriver(device_) : nullptr;

        return name ? name : "none";
    }
}
