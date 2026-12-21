#include "gpu_capture.h"

#include "backends.h"
#include "bundle_files.h"
#include "cli.h"
#include "log.h"
#include "scale.h"

namespace creact::smoke {
    namespace {
        constexpr size_t kPixels = size_t(kLogicalWidth) * size_t(kLogicalHeight);

        SDL_GPUTexture *createColorTarget(SDL_GPUDevice *device) {
            SDL_GPUTextureCreateInfo info{};
            info.type = SDL_GPU_TEXTURETYPE_2D;
            info.format = SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM;
            info.usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER;
            info.width = kLogicalWidth;
            info.height = kLogicalHeight;
            info.layer_count_or_depth = 1;
            info.num_levels = 1;
            info.sample_count = SDL_GPU_SAMPLECOUNT_1;

            return SDL_CreateGPUTexture(device, &info);
        }

        SDL_GPUTransferBuffer *createDownloadBuffer(SDL_GPUDevice *device) {
            SDL_GPUTransferBufferCreateInfo info{};
            info.usage = SDL_GPU_TRANSFERBUFFERUSAGE_DOWNLOAD;
            info.size = Uint32(kPixels * 4);

            return SDL_CreateGPUTransferBuffer(device, &info);
        }

        bool failWithSdlError(const char *what) {
            logf("%s failed: %s\n", what, SDL_GetError());

            return false;
        }

        void clearTarget(SDL_GPUCommandBuffer *cmd, SDL_GPUTexture *color) {
            SDL_GPUColorTargetInfo ct = {};
            ct.texture = color;
            ct.clear_color = kClearColor;
            ct.load_op = SDL_GPU_LOADOP_CLEAR;
            ct.store_op = SDL_GPU_STOREOP_STORE;
            SDL_EndGPURenderPass(SDL_BeginGPURenderPass(cmd, &ct, 1, nullptr));
        }

        void recordDownload(SDL_GPUCommandBuffer *cmd, const GpuCapture &capture) {
            SDL_GPUCopyPass *cp = SDL_BeginGPUCopyPass(cmd);
            SDL_GPUTextureRegion src{};
            src.texture = capture.color;
            src.w = kLogicalWidth;
            src.h = kLogicalHeight;
            src.d = 1;
            SDL_GPUTextureTransferInfo dst{};
            dst.transfer_buffer = capture.download;
            dst.pixels_per_row = kLogicalWidth;
            dst.rows_per_layer = kLogicalHeight;
            SDL_DownloadFromGPUTexture(cp, &src, &dst);
            SDL_EndGPUCopyPass(cp);
        }

        bool submitAndWait(SDL_GPUDevice *device, SDL_GPUCommandBuffer *cmd) {
            SDL_GPUFence *fence = SDL_SubmitGPUCommandBufferAndAcquireFence(cmd);
            if (!fence) return failWithSdlError("submit fence");

            SDL_WaitForGPUFences(device, true, &fence, 1);
            SDL_ReleaseGPUFence(device, fence);

            return true;
        }

        std::vector<uint8_t> bgraToRgba(const uint8_t *bgra) {
            std::vector<uint8_t> rgba(kPixels * 4);
            for (size_t i = 0; i < kPixels; ++i) {
                rgba[i * 4 + 0] = bgra[i * 4 + 2];
                rgba[i * 4 + 1] = bgra[i * 4 + 1];
                rgba[i * 4 + 2] = bgra[i * 4 + 0];
                rgba[i * 4 + 3] = bgra[i * 4 + 3];
            }

            return rgba;
        }

        std::optional<std::vector<uint8_t>> readDownload(const GpuCapture &capture) {
            void *mapped = SDL_MapGPUTransferBuffer(capture.device, capture.download, false);
            if (!mapped) {
                failWithSdlError("SDL_MapGPUTransferBuffer");

                return std::nullopt;
            }

            std::vector<uint8_t> rgba = bgraToRgba(static_cast<const uint8_t *>(mapped));
            SDL_UnmapGPUTransferBuffer(capture.device, capture.download);

            return rgba;
        }

        bool createTargets(GpuCapture &capture) {
            capture.color = createColorTarget(capture.device);
            if (!capture.color) return failWithSdlError("SDL_CreateGPUTexture");

            capture.download = createDownloadBuffer(capture.device);
            if (!capture.download) return failWithSdlError("SDL_CreateGPUTransferBuffer");

            return true;
        }
    }

    GpuCapture::~GpuCapture() {
        if (download) SDL_ReleaseGPUTransferBuffer(device, download);

        if (color) SDL_ReleaseGPUTexture(device, color);

        if (device) SDL_DestroyGPUDevice(device);
    }

    int acquireGpu(const SmokeBackend &backend, const std::string &assetsRoot, GpuCapture &capture) {
        std::string deviceHow;
        capture.device = createOffscreenDevice(backend, deviceHow);
        if (!capture.device) {
            logf("[smoke] SKIP: SDL_CreateGPUDevice(%s) failed: %s\n", backend.name, deviceHow.c_str());

            return kSkipExitCode;
        }

        logf("[smoke] gpu device: %s\n", deviceHow.c_str());

        if (!shaderBlobsPresent(capture.device, assetsRoot)) {
            logf("[smoke] SKIP: no compiled shader blobs under %s/shaders for a format this GPU device "
                 "accepts. Build them into the bundle with scripts/build-shaders.ts (needs shadercross, "
                 "or dxc/fxc/glslc per format).\n",
                 assetsRoot.c_str());

            return kSkipExitCode;
        }

        return createTargets(capture) ? 0 : 1;
    }

    std::optional<std::vector<uint8_t>> renderAndRead(Host &host, const GpuCapture &capture) {
        SDL_GPUCommandBuffer *cmd = SDL_AcquireGPUCommandBuffer(capture.device);
        if (!cmd) {
            failWithSdlError("SDL_AcquireGPUCommandBuffer");

            return std::nullopt;
        }

        clearTarget(cmd, capture.color);
        host.renderInto(cmd, capture.color, kLogicalWidth, kLogicalHeight);
        recordDownload(cmd, capture);
        if (!submitAndWait(capture.device, cmd)) return std::nullopt;

        return readDownload(capture);
    }
}
