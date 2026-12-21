#include "backends.h"

#include "backend_gl.h"
#include "backend_gpu.h"
#include "log.h"
#include "scale.h"

#include <cstdlib>
#include <cstring>

namespace creact::smoke {
    namespace {
        const SmokeBackend kBackends[] = {
            {"auto", "SDL picks the best GPU driver", nullptr, BackendKind::GPU, CREACT_RENDER_BACKEND_SDL3GPU,
             gpuAvailable, gpuCreateWindow, gpuAttach, gpuBeginFrame, gpuEndFrame, gpuDestroy},
            {"vulkan", "SDL3 GPU on Vulkan", "vulkan", BackendKind::GPU, CREACT_RENDER_BACKEND_SDL3GPU, gpuAvailable,
             gpuCreateWindow, gpuAttach, gpuBeginFrame, gpuEndFrame, gpuDestroy},
            {"d3d12", "SDL3 GPU on Direct3D 12", "direct3d12", BackendKind::GPU, CREACT_RENDER_BACKEND_SDL3GPU,
             gpuAvailable, gpuCreateWindow, gpuAttach, gpuBeginFrame, gpuEndFrame, gpuDestroy},
#if defined(__APPLE__)
            {"metal", "SDL3 GPU on Metal", "metal", BackendKind::GPU, CREACT_RENDER_BACKEND_SDL3GPU, gpuAvailable,
             gpuCreateWindow, gpuAttach, gpuBeginFrame, gpuEndFrame, gpuDestroy},
#endif
#if defined(CREACT_BACKEND_OPENGL)
            {"opengl", "OpenGL 3.3 core via SDL_GL", nullptr, BackendKind::GL, CREACT_RENDER_BACKEND_OPENGL,
             glAvailable, glCreateWindow, glAttach, glBeginFrame, glEndFrame, glDestroy},
#endif
        };

        constexpr int kBackendCount = int(sizeof(kBackends) / sizeof(kBackends[0]));

        const SmokeBackend *findBackend(const char *name) {
            if (!name || !*name) return nullptr;

            for (int i = 0; i < kBackendCount; ++i) {
                if (std::strcmp(kBackends[i].name, name) == 0) return &kBackends[i];
            }

            return nullptr;
        }
    }

    std::string backendNameList() {
        std::string out;
        for (int i = 0; i < kBackendCount; ++i) {
            if (i) out += ", ";

            out += kBackends[i].name;
        }

        return out;
    }

    void printBackends(std::FILE *out) {
        emitTo(out, "creact smoke backends:\n");
        for (int i = 0; i < kBackendCount; ++i) {
            const SmokeBackend &b = kBackends[i];
            std::string why;
            const bool ok = b.available && b.available(b, &why);
            emitTo(out, "  %-8s %-32s %s%s%s\n", b.name, b.description, ok ? "available" : "unavailable",
                   ok ? "" : ": ", ok ? "" : why.c_str());
        }

        const int drivers = SDL_GetNumGPUDrivers();
        emitTo(out, "SDL GPU drivers compiled in (%d):\n", drivers);
        for (int i = 0; i < drivers; ++i) {
            const char *name = SDL_GetGPUDriver(i);
            const bool ok = name && SDL_GPUSupportsShaderFormats(kShaderFormats, name);
            emitTo(out, "  %-12s %s\n", name ? name : "?", ok ? "usable" : "not usable here");
        }
        if (out) std::fflush(out);

        flushLog();
    }

    int listBackends() {
        SDL_Init(SDL_INIT_VIDEO);
        printBackends(stdout);
        SDL_Quit();

        return 0;
    }

    const SmokeBackend *resolveBackend(const std::string &requested, std::string *error) {
        std::string name = requested;
        if (name.empty()) {
            const char *env = std::getenv("CREACT_SMOKE_BACKEND");
            if (env && *env) name = env;
        }

        if (name.empty()) name = "auto";

        const SmokeBackend *b = findBackend(name.c_str());
        if (!b) {
            if (error) *error = "unknown backend '" + name + "'. Valid names: " + backendNameList();

            return nullptr;
        }

        return b;
    }

    bool openBackend(const SmokeBackend &backend, BackendContext &ctx, const char *title, int w, int h) {
        if (!backend.createWindow(backend, ctx, title, w, h)) return false;

        if (!backend.attach(backend, ctx)) return false;

        return true;
    }

    void closeBackend(const SmokeBackend &backend, BackendContext &ctx) {
        if (backend.destroy) backend.destroy(backend, ctx);

        if (ctx.window) {
            SDL_DestroyWindow(ctx.window);
            ctx.window = nullptr;
        }
    }

    void renderFrame(const SmokeBackend &backend, BackendContext &ctx, Host &host) {
        FrameContext frame{};
        if (!backend.beginFrame(backend, ctx, frame)) return;

        if (backend.hostBackend == CREACT_RENDER_BACKEND_OPENGL) {
            host.renderFrame(frame.width, frame.height);
        } else {
            const ContentExtent extent = contentExtentForPixels(frame.width, frame.height);
            host.renderInto(frame.cmd, frame.swapchain, extent.width, extent.height);
        }

        backend.endFrame(backend, ctx, frame);
    }

    void applyBackendToCreateInfo(const SmokeBackend &backend, const BackendContext &ctx, Host::CreateInfo &ci) {
        ci.nativeWindow = ctx.window;
        ci.backend = backend.hostBackend;
        ci.nativeDevice = (backend.kind == BackendKind::GL) ? nullptr : ctx.device;
    }

    SDL_GPUDevice *createOffscreenDevice(const SmokeBackend &backend, std::string &how) {
        if (backend.driverName) {
            SDL_GPUDevice *device = SDL_CreateGPUDevice(kShaderFormats, false, backend.driverName);
            if (device) {
                how = std::string("driver=") + backend.driverName + " formats=spirv|dxil|msl";
            } else {
                how = std::string("driver=") + backend.driverName + " formats=spirv|dxil|msl failed: " + SDL_GetError();
            }

            return device;
        }

        if (SDL_GPUDevice *device = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV, false, nullptr)) {
            how = "driver=auto formats=spirv";

            return device;
        }

        const std::string spirvError = SDL_GetError();

        if (SDL_GPUDevice *device = SDL_CreateGPUDevice(kShaderFormats, false, nullptr)) {
            how = "driver=auto formats=spirv|dxil|msl (spirv-only unavailable: " + spirvError + ")";

            return device;
        }

        const std::string autoError = SDL_GetError();

        const int drivers = SDL_GetNumGPUDrivers();
        for (int i = 0; i < drivers; ++i) {
            const char *name = SDL_GetGPUDriver(i);
            if (!name) continue;

            if (SDL_GPUDevice *device = SDL_CreateGPUDevice(kShaderFormats, false, name)) {
                how = std::string("driver=") + name + " formats=spirv|dxil|msl (auto unavailable: " + autoError + ")";

                return device;
            }
        }

        how = "no usable GPU device (spirv-only: " + spirvError + ", auto: " + autoError + ")";

        return nullptr;
    }
}
