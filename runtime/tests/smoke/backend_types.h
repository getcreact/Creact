#ifndef CREACT_SMOKE_BACKEND_TYPES_H
#define CREACT_SMOKE_BACKEND_TYPES_H

#include <creact/creact.h>

#include <SDL3/SDL.h>

#include <optional>
#include <string>

namespace creact::smoke {
    inline constexpr SDL_GPUShaderFormat kShaderFormats = SDL_GPU_SHADERFORMAT_SPIRV | SDL_GPU_SHADERFORMAT_DXIL |
                                                          SDL_GPU_SHADERFORMAT_MSL;

    inline constexpr SDL_FColor kClearColor{0.04f, 0.06f, 0.10f, 1.0f};

    enum class BackendKind { GPU, GL };

    struct ViewportReading {
        int pixelW = 0;
        int pixelH = 0;
        float scale = 0.0f;

        bool operator==(const ViewportReading &) const = default;
    };

    struct BackendContext {
        SDL_Window *window = nullptr;
        SDL_GPUDevice *device = nullptr;
        SDL_GLContext glContext = nullptr;
        int width = 0;
        int height = 0;
        std::string error;
        std::optional<ViewportReading> loggedViewport;
    };

    struct FrameContext {
        SDL_GPUCommandBuffer *cmd = nullptr;
        SDL_GPUTexture *swapchain = nullptr;
        int width = 0;
        int height = 0;
    };

    struct SmokeBackend {
        const char *name;
        const char *description;
        const char *driverName;
        BackendKind kind;
        creact_render_backend hostBackend;

        bool (*available)(const SmokeBackend &, std::string *why);

        bool (*createWindow)(const SmokeBackend &, BackendContext &, const char *title, int w, int h);

        bool (*attach)(const SmokeBackend &, BackendContext &);

        bool (*beginFrame)(const SmokeBackend &, BackendContext &, FrameContext &);

        void (*endFrame)(const SmokeBackend &, BackendContext &, FrameContext &);

        void (*destroy)(const SmokeBackend &, BackendContext &);
    };
}

#endif
