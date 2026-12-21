#include "backends.h"
#include "bundle_files.h"
#include "cli.h"
#include "gpu_capture.h"
#include "log.h"
#include "logging_router.h"
#include "offscreen_verify.h"
#include "scale.h"

#include <creact/creact.hpp>
#include <creact/modules/browser_layout.hpp>
#include <creact/modules/svg_raster.hpp>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <stb_image_write.h>

#include <SDL3/SDL.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace creact::smoke {
    namespace {
        constexpr int kWarmupTicks = 16;
        constexpr float kTickSeconds = 1.0f / 60.0f;

        struct CaptureOptions {
            std::string assetsRoot;
            const char *outPath = "smoke.png";
            int screen = -1;
            PixelChecks checks;
        };

        void printUsage(const char *argv0) {
            logf("Usage: %s <assets_root> [output.png] [options]\n"
                 "  --backend NAME    SDL3 GPU backend to capture with (default auto)\n"
                 "  --list-backends   print the available backends and exit\n"
                 "  --screen N        push a nav/screen event for screen N before capturing\n"
                 "  --compare FILE    diff the capture against a baseline PNG\n"
                 "  --tolerance N     per-channel tolerance (default 2)\n"
                 "  --max-diff R      max fraction of differing pixels (default 0.002)\n"
                 "  --require-content fail if the capture is essentially blank\n",
                 argv0);
        }

        const char *optionValue(int &i, int argc, char *argv[], const char *name) {
            if (std::strcmp(argv[i], name) != 0 || i + 1 >= argc) return nullptr;

            return argv[++i];
        }

        bool parseCaptureOptions(int argc, char *argv[], CaptureOptions &o) {
            for (int i = 2; i < argc; ++i) {
                if (const char *v = optionValue(i, argc, argv, "--screen")) o.screen = std::atoi(v);
                else if (const char *v = optionValue(i, argc, argv, "--compare")) o.checks.baselinePath = v;
                else if (const char *v = optionValue(i, argc, argv, "--tolerance")) o.checks.tolerance = std::atoi(v);
                else if (const char *v = optionValue(i, argc, argv, "--max-diff")) o.checks.maxDiffRatio = std::atof(v);
                else if (std::strcmp(argv[i], "--require-content") == 0) o.checks.requireContent = true;
                else if (argv[i][0] != '-') o.outPath = argv[i];
                else {
                    logf("unknown argument: %s\n", argv[i]);

                    return false;
                }
            }

            return true;
        }

        bool initHeadlessVideo() {
            if (!SDL_GetHint(SDL_HINT_VIDEO_DRIVER)) SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "dummy");

            if (SDL_Init(SDL_INIT_VIDEO)) return true;

            logf("SDL_Init failed: %s\n", SDL_GetError());

            return false;
        }

        std::unique_ptr<Host> createCaptureHost(const CaptureOptions &o, SDL_GPUDevice *device, IBridgeRouter *router) {
            Host::CreateInfo ci;
            ci.nativeWindow = nullptr;
            ci.nativeDevice = device;
            ci.logicalWidth = kLogicalWidth;
            ci.logicalHeight = kLogicalHeight;
            ci.deviceScale = 1.0f;
            ci.assetsRoot = o.assetsRoot;
            ci.router = router;
            ci.modules = {browserLayout(), svgRaster()};

            return std::make_unique<Host>(std::move(ci));
        }

        void selectScreen(Host &host, int screen) {
            if (screen < 0) return;

            char msg[64];
            std::snprintf(msg, sizeof(msg), "{\"type\":\"nav/screen\",\"screen\":%d}", screen);
            host.pushEvent(msg);
        }

        bool writePng(const char *path, const std::vector<uint8_t> &rgba) {
            if (stbi_write_png(path, kLogicalWidth, kLogicalHeight, 4, rgba.data(), kLogicalWidth * 4)) return true;

            logf("stbi_write_png(%s) failed\n", path);

            return false;
        }

        int capture(const SmokeBackend &backend, const CaptureOptions &o) {
            GpuCapture gpu;
            if (const int failed = acquireGpu(backend, o.assetsRoot, gpu); failed != 0) return failed;

            LoggingRouter router;
            auto host = createCaptureHost(o, gpu.device, &router);
            if (!host->ok()) {
                logf("creact::Host failed to initialize\n");

                return 1;
            }

            host->setOpen(true);
            selectScreen(*host, o.screen);
            for (int i = 0; i < kWarmupTicks; ++i) host->tick(kTickSeconds);

            const std::optional<std::vector<uint8_t>> rgba = renderAndRead(*host, gpu);
            if (!rgba || !writePng(o.outPath, *rgba)) return 1;

            logf("[smoke] wrote %s (%dx%d), screen=%d, bridge dispatches=%d\n", o.outPath, kLogicalWidth,
                 kLogicalHeight, o.screen, router.dispatchCount);

            return verifyCapture(o.checks, *rgba);
        }

        const SmokeBackend *captureBackend(const std::string &name) {
            std::string error;
            const SmokeBackend *backend = resolveBackend(name, &error);
            if (!backend) {
                logf("%s\n", error.c_str());

                return nullptr;
            }

            if (backend->kind == BackendKind::GL) {
                logf("offscreen capture does not support the '%s' backend. Use one of the SDL3 GPU backends\n",
                     backend->name);

                return nullptr;
            }

            return backend;
        }
    }
}

int main(int argc, char *argv[]) {
    using namespace creact::smoke;

    const bool listOnly = takeFlag(argc, argv, "--list-backends");
    std::string backendName;
    takeFlagValue(argc, argv, "--backend", backendName);
    if (listOnly) return listBackends();

    const SmokeBackend *backend = captureBackend(backendName);
    if (!backend) return 2;

    if (argc < 2) {
        printUsage(argv[0]);

        return 2;
    }

    CaptureOptions options;
    options.assetsRoot = argv[1];
    if (!bundlePresent(options.assetsRoot)) {
        logf("[smoke] SKIP: no app.bundle.js under %s. "
             "Pass the output directory of an app built with vite-plugin-creact.\n",
             options.assetsRoot.c_str());

        return kSkipExitCode;
    }

    if (!parseCaptureOptions(argc, argv, options)) return 2;

    if (!initHeadlessVideo()) return 1;

    const int exitCode = capture(*backend, options);
    SDL_Quit();

    return exitCode;
}
