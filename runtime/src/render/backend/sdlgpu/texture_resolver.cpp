#include "creact/sdlgpu_texture_resolver.hpp"

#include "assets/asset_sources.h"
#include "diagnostics/log.h"
#include "render/image_decode.h"

#include <SDL3/SDL.h>

#include <cstring>
#include <memory>
#include <utility>

namespace creact {
    namespace {
        class SdlGpuUploader final : public TextureUploader {
        public:
            SdlGpuUploader(SDL_GPUDevice *device, AssetSourceRef assets)
                : device_(device), assets_(std::move(assets)) {}

            void destroy(uintptr_t handle) override {
                if (!device_ || handle == 0) return;

                SDL_ReleaseGPUTexture(device_, reinterpret_cast<SDL_GPUTexture *>(handle));
            }

            uintptr_t upload(const std::string &asset) override {
                if (!device_) return 0;

                const DecodedImage image = decodeImageOrWarn(assets_, asset);
                if (!image) return 0;

                SDL_GPUTexture *texture = createTexture(image.width, image.height);
                if (!texture) {
                    CREACT_LOG_WARN("creact: SDL_CreateGPUTexture(\"%s\") failed: %s", asset.c_str(), SDL_GetError());

                    return 0;
                }

                if (!copyPixels(image, texture, asset)) {
                    SDL_ReleaseGPUTexture(device_, texture);

                    return 0;
                }

                return reinterpret_cast<uintptr_t>(texture);
            }

        private:
            SDL_GPUTexture *createTexture(uint32_t width, uint32_t height) const {
                SDL_GPUTextureCreateInfo tci{};
                tci.type = SDL_GPU_TEXTURETYPE_2D;
                tci.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
                tci.usage = SDL_GPU_TEXTUREUSAGE_SAMPLER;
                tci.width = width;
                tci.height = height;
                tci.layer_count_or_depth = 1;
                tci.num_levels = 1;
                tci.sample_count = SDL_GPU_SAMPLECOUNT_1;

                return SDL_CreateGPUTexture(device_, &tci);
            }

            bool copyPixels(const DecodedImage &image, SDL_GPUTexture *texture, const std::string &asset) const {
                SDL_GPUTransferBufferCreateInfo tbci{};
                tbci.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
                tbci.size = image.byteSize();

                SDL_GPUTransferBuffer *transfer = SDL_CreateGPUTransferBuffer(device_, &tbci);
                void *mapped = transfer ? SDL_MapGPUTransferBuffer(device_, transfer, false) : nullptr;
                SDL_GPUCommandBuffer *cmd = mapped ? SDL_AcquireGPUCommandBuffer(device_) : nullptr;
                if (!cmd) {
                    CREACT_LOG_WARN("creact: could not stage \"%s\" for upload: %s", asset.c_str(), SDL_GetError());
                    if (mapped) SDL_UnmapGPUTransferBuffer(device_, transfer);

                    if (transfer) SDL_ReleaseGPUTransferBuffer(device_, transfer);

                    return false;
                }

                std::memcpy(mapped, image.pixels.get(), image.byteSize());
                SDL_UnmapGPUTransferBuffer(device_, transfer);
                const bool copied = submitCopy(cmd, transfer, texture, image.width, image.height);
                SDL_ReleaseGPUTransferBuffer(device_, transfer);
                if (!copied) CREACT_LOG_WARN("creact: uploading \"%s\" failed: %s", asset.c_str(), SDL_GetError());

                return copied;
            }

            static bool submitCopy(SDL_GPUCommandBuffer *cmd, SDL_GPUTransferBuffer *transfer, SDL_GPUTexture *texture,
                                   uint32_t width, uint32_t height) {
                SDL_GPUTextureTransferInfo source{};
                source.transfer_buffer = transfer;
                source.pixels_per_row = width;
                source.rows_per_layer = height;

                SDL_GPUTextureRegion destination{};
                destination.texture = texture;
                destination.w = width;
                destination.h = height;
                destination.d = 1;

                SDL_GPUCopyPass *copy = SDL_BeginGPUCopyPass(cmd);
                if (copy) {
                    SDL_UploadToGPUTexture(copy, &source, &destination, false);
                    SDL_EndGPUCopyPass(copy);
                }

                return SDL_SubmitGPUCommandBuffer(cmd) && copy;
            }

            SDL_GPUDevice *device_;
            AssetSourceRef assets_;
        };
    }

    SdlGpuTextureResolver::SdlGpuTextureResolver(SDL_GPUDevice *device, const IAssetSource *assets, bool cacheFailures)
        : TextureResolver(std::make_unique<SdlGpuUploader>(device, AssetSourceRef(std::string(), assets)),
                          cacheFailures) {
    }

    SdlGpuTextureResolver::SdlGpuTextureResolver(SDL_GPUDevice *device, std::string assetsRoot, bool cacheFailures)
        : TextureResolver(std::make_unique<SdlGpuUploader>(device, AssetSourceRef(std::move(assetsRoot))),
                          cacheFailures) {
    }

    SDL_GPUTexture *SdlGpuTextureResolver::texture(const std::string &asset) {
        return reinterpret_cast<SDL_GPUTexture *>(resolve(asset));
    }

    std::function<void *(const std::string &)> SdlGpuTextureResolver::callback() {
        return [this](const std::string &asset) -> void * { return reinterpret_cast<void *>(resolve(asset)); };
    }
}
