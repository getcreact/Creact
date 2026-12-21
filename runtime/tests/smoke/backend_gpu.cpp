#include "backend_gpu.h"

#include "sdl_error.h"

namespace creact::smoke {
    bool gpuAvailable(const SmokeBackend &b, std::string *why) {
        if (SDL_GPUSupportsShaderFormats(kShaderFormats, b.driverName)) return true;

        if (why) *why = sdlErrorOr("no compatible GPU driver");

        return false;
    }

    bool gpuCreateWindow(const SmokeBackend &, BackendContext &ctx, const char *title, int w, int h) {
        ctx.window = SDL_CreateWindow(title, w, h, SDL_WINDOW_RESIZABLE);
        if (!ctx.window) {
            ctx.error = std::string("SDL_CreateWindow failed: ") + SDL_GetError();

            return false;
        }

        ctx.width = w;
        ctx.height = h;

        return true;
    }

    bool gpuAttach(const SmokeBackend &b, BackendContext &ctx) {
        ctx.device = SDL_CreateGPUDevice(kShaderFormats, false, b.driverName);
        if (!ctx.device) {
            ctx.error = std::string("SDL_CreateGPUDevice(") + (b.driverName ? b.driverName : "auto") +
                        ") failed: " + SDL_GetError();

            return false;
        }

        if (ctx.window && !SDL_ClaimWindowForGPUDevice(ctx.device, ctx.window)) {
            ctx.error = std::string("SDL_ClaimWindowForGPUDevice failed: ") + SDL_GetError();
            SDL_DestroyGPUDevice(ctx.device);
            ctx.device = nullptr;

            return false;
        }

        return true;
    }

    bool gpuBeginFrame(const SmokeBackend &, BackendContext &ctx, FrameContext &frame) {
        frame.cmd = SDL_AcquireGPUCommandBuffer(ctx.device);
        if (!frame.cmd) return false;

        Uint32 swapW = 0, swapH = 0;
        if (!SDL_WaitAndAcquireGPUSwapchainTexture(frame.cmd, ctx.window, &frame.swapchain, &swapW, &swapH) ||
            !frame.swapchain) {
            SDL_SubmitGPUCommandBuffer(frame.cmd);
            frame.cmd = nullptr;

            return false;
        }

        frame.width = int(swapW);
        frame.height = int(swapH);

        SDL_GPUColorTargetInfo ct = {};
        ct.texture = frame.swapchain;
        ct.clear_color = kClearColor;
        ct.load_op = SDL_GPU_LOADOP_CLEAR;
        ct.store_op = SDL_GPU_STOREOP_STORE;
        SDL_GPURenderPass *pass = SDL_BeginGPURenderPass(frame.cmd, &ct, 1, nullptr);
        SDL_EndGPURenderPass(pass);

        return true;
    }

    void gpuEndFrame(const SmokeBackend &, BackendContext &, FrameContext &frame) {
        if (frame.cmd) SDL_SubmitGPUCommandBuffer(frame.cmd);
    }

    void gpuDestroy(const SmokeBackend &, BackendContext &ctx) {
        if (ctx.device) {
            if (ctx.window) SDL_ReleaseWindowFromGPUDevice(ctx.device, ctx.window);

            SDL_DestroyGPUDevice(ctx.device);
            ctx.device = nullptr;
        }
    }
}
