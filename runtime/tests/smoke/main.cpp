#include "backends.h"
#include "cli.h"
#include "log.h"
#include "logging_router.h"
#include "scale.h"
#include "window_loop.h"
#include "window_scaling.h"

#include <creact/creact.hpp>
#include <creact/modules/browser_layout.hpp>
#include <creact/modules/svg_raster.hpp>

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <cstdlib>
#include <string>

namespace creact::smoke {
    namespace {
        constexpr float kAspect = float(kLogicalWidth) / float(kLogicalHeight);

        void logControls(const char *prefix) {
            if (prefix && *prefix) logf("%s", prefix);

            logf("  <assets_root>     directory the creact bundle and assets load from\n");
            logf("  --backend NAME    one of: %s (default auto)\n", backendNameList().c_str());
            logf("  --scale S         presentation scale, %.2f to %.2f (default 1.00)\n", kMinScale, kMaxScale);
            logf("                    the logical stage is always %dx%d, S only sizes the\n", kLogicalWidth,
                 kLogicalHeight);
            logf("                    window to %d*S x %d*S, clamped to the usable display\n", kLogicalWidth,
                 kLogicalHeight);
            logf("  --always-redraw   present every loop iteration, not only when needsRedraw()\n");
            logf("  --list-backends   print the available backends and exit\n");
            logf("  --console         force a console window for logging\n");
            logf("  --help            print this text and exit\n");
            logf("Keys:\n");
            logf("  Ctrl + / Ctrl =   step the presentation scale up\n");
            logf("  Ctrl -            step the presentation scale down\n");
            logf("  Ctrl 0            reset the presentation scale to 1.00\n");
            logf("  Escape            quit\n");
            logf("Resizing the window by hand keeps the logical stage at %dx%d, derives the\n", kLogicalWidth,
                 kLogicalHeight);
            logf("scale from the window size with the aspect ratio preserved, and letterboxes\n");
            logf("the remainder with the clear color. The window title always shows the\n");
            logf("backend, the current scale, the logical size and the window size.\n");
        }

        struct SmokeOptions {
            bool alwaysRedraw = false;
            bool listOnly = false;
            bool forceConsole = false;
            bool help = false;
            std::string backendName;
            float requestedScale = 1.0f;
        };

        SmokeOptions takeOptions(int &argc, char **argv) {
            SmokeOptions o;
            o.alwaysRedraw = takeFlag(argc, argv, "--always-redraw");
            o.listOnly = takeFlag(argc, argv, "--list-backends");
            o.forceConsole = takeFlag(argc, argv, "--console");
            const bool longHelp = takeFlag(argc, argv, "--help");
            const bool shortHelp = takeFlag(argc, argv, "-h");
            o.help = longHelp || shortHelp;
            takeFlagValue(argc, argv, "--backend", o.backendName);

            std::string scaleArg;
            if (takeFlagValue(argc, argv, "--scale", scaleArg) && !scaleArg.empty()) {
                o.requestedScale = clampScaleToRange(float(std::atof(scaleArg.c_str())));
            }

            return o;
        }

        int shutDown(int exitCode) {
            SDL_Quit();
            shutdownLogging();

            return exitCode;
        }

        Host::CreateInfo windowedCreateInfo(const SmokeBackend &backend, const BackendContext &ctx,
                                            const std::string &assetsRoot, float scale, IBridgeRouter *router) {
            Host::CreateInfo ci;
            ci.logicalWidth = kLogicalWidth;
            ci.logicalHeight = kLogicalHeight;
            ci.deviceScale = windowPixelDensity(ctx.window) * scale;
            ci.assetsRoot = assetsRoot;
            ci.router = router;
            ci.modules = {browserLayout(), svgRaster()};
            applyBackendToCreateInfo(backend, ctx, ci);

            return ci;
        }

        int runHost(const SmokeBackend &backend, BackendContext &ctx, const std::string &assetsRoot,
                    const WindowGeometry &startup, bool alwaysRedraw) {
            LoggingRouter router;
            Host host(windowedCreateInfo(backend, ctx, assetsRoot, startup.scale, &router));
            if (!host.ok()) {
                logf("creact::Host failed to initialize\n");

                return 1;
            }

            host.setOpen(true);
            logControls("[smoke] controls:\n");
            const float scale = applyScale(host, ctx, backend, startup.scale, "initial");

            WindowLoop loop(host, ctx, backend, scale, alwaysRedraw);
            loop.run();
            loop.logStats();

            return 0;
        }

        int runWindowed(const SmokeBackend &backend, const std::string &assetsRoot, const SmokeOptions &o) {
            const WindowGeometry startup = startupGeometry(o.requestedScale);
            BackendContext ctx;
            if (!openBackend(backend, ctx, "creact smoke", startup.width, startup.height)) {
                logf("[smoke] backend '%s' failed: %s\n", backend.name, ctx.error.c_str());
                closeBackend(backend, ctx);

                return 1;
            }

            logf("[smoke] backend '%s' ready\n", backend.name);
            if (!SDL_SetWindowAspectRatio(ctx.window, kAspect, kAspect)) {
                logf("[smoke] window aspect lock unavailable: %s\n", SDL_GetError());
            }

            const int exitCode = runHost(backend, ctx, assetsRoot, startup, o.alwaysRedraw);
            closeBackend(backend, ctx);

            return exitCode;
        }
    }
}

int main(int argc, char *argv[]) {
    using namespace creact::smoke;

    const SmokeOptions options = takeOptions(argc, argv);
    initLogging(argv[0], options.forceConsole || options.listOnly || options.help);

    if (options.help) {
        logf("Usage: %s <assets_root> [options]\n", argv[0]);
        logControls(nullptr);
        shutdownLogging();

        return 0;
    }

    std::string backendError;
    const SmokeBackend *backend = resolveBackend(options.backendName, &backendError);
    if (!backend && !options.listOnly) {
        logf("%s\n", backendError.c_str());
        shutdownLogging();

        return 2;
    }

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        logf("SDL_Init failed: %s\n", SDL_GetError());
        shutdownLogging();

        return 1;
    }

    if (options.listOnly) {
        printBackends(stdout);

        return shutDown(0);
    }

    if (argc < 2) {
        logf("Usage: %s <assets_root> [options]\n", argv[0]);
        logControls(nullptr);

        return shutDown(2);
    }

    return shutDown(runWindowed(*backend, argv[1], options));
}
