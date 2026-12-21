#include "backends.h"
#include "bundle_files.h"
#include "cli.h"
#include "log.h"
#include "logging_router.h"
#include "scale.h"

#include <creact/creact.hpp>
#include <creact/creact_sdl.h>
#include <creact/modules/browser_layout.hpp>
#include <creact/modules/svg_raster.hpp>

#include <SDL3/SDL.h>

#include <cstdlib>
#include <string>
#include <string_view>

namespace creact::smoke {
    namespace {
        constexpr int kDefaultTicks = 8;
        constexpr int kSettleTicks = 4;
        constexpr int kExpectedDispatches = 2;
        constexpr float kTickSeconds = 1.0f / 60.0f;
        constexpr float kClickX = 640.0f;
        constexpr float kClickY = 402.0f;

        const char *wireEncodingFrom(std::string_view message) {
            if (message.find("command ring: ") == std::string_view::npos) return nullptr;

            if (message.find("disabled at build time") != std::string_view::npos) {
                return "json (disabled at build time)";
            }

            if (message.find("CREACT_DISABLE_COMMAND_RING") != std::string_view::npos) {
                return "json (disabled by CREACT_DISABLE_COMMAND_RING)";
            }

            if (message.find("first flush") != std::string_view::npos) return "ring";

            return nullptr;
        }

        void listenForWireEncoding(const char *&wireEncoding) {
            setLogSink([&wireEncoding](creact_log_level level, const char *message) {
                if (const char *encoding = wireEncodingFrom(message)) wireEncoding = encoding;

                logf("[creact:%d] %s\n", int(level), message);
            });
        }

        void tickTimes(Host &host, int ticks) {
            for (int i = 0; i < ticks; ++i) host.tick(kTickSeconds);
        }

        void sendSdl(Host &host, const SDL_Event &sdl) {
            creact_event ce{};
            if (creact_event_from_sdl(&sdl, 1.0f, &ce)) host.handleEvent(ce);
        }

        void clickCentre(Host &host) {
            SDL_Event ev{};
            ev.type = SDL_EVENT_MOUSE_MOTION;
            ev.motion.x = kClickX;
            ev.motion.y = kClickY;
            sendSdl(host, ev);

            ev.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
            ev.button.x = kClickX;
            ev.button.y = kClickY;
            ev.button.button = SDL_BUTTON_LEFT;
            sendSdl(host, ev);

            ev.type = SDL_EVENT_MOUSE_BUTTON_UP;
            sendSdl(host, ev);
        }

        Host::CreateInfo headlessCreateInfo(const std::string &assetsRoot, IBridgeRouter *router) {
            Host::CreateInfo ci;
            ci.nativeWindow = nullptr;
            ci.nativeDevice = nullptr;
            ci.logicalWidth = kLogicalWidth;
            ci.logicalHeight = kLogicalHeight;
            ci.deviceScale = 1.0f;
            ci.assetsRoot = assetsRoot;
            ci.router = router;
            ci.modules = {browserLayout(), svgRaster()};

            return ci;
        }

        int verdict(const LoggingRouter &router) {
            if (router.dispatchCount < kExpectedDispatches) {
                logf("[smoke] FAIL: expected at least %d bridge dispatches (mount + click), got %d\n",
                     kExpectedDispatches, router.dispatchCount);

                return 1;
            }

            logf("[smoke] PASS\n");

            return 0;
        }

        bool driveHost(const std::string &assetsRoot, int ticks, LoggingRouter &router) {
            logf("[smoke] creating host (assetsRoot=%s)\n", assetsRoot.c_str());
            Host host(headlessCreateInfo(assetsRoot, &router));
            if (!host.ok()) {
                logf("creact::Host failed to initialize\n");

                return false;
            }

            host.setOpen(true);
            logf("[smoke] ticking %d times...\n", ticks);
            tickTimes(host, ticks);
            clickCentre(host);
            tickTimes(host, kSettleTicks);

            return true;
        }

        int runHeadless(const std::string &assetsRoot, int ticks) {
            LoggingRouter router;
            const char *wireEncoding = "json (ring never flushed)";
            listenForWireEncoding(wireEncoding);
            const bool drove = driveHost(assetsRoot, ticks, router);
            setLogSink({});
            if (!drove) return 1;

            logf("[smoke] wire encoding: %s\n", wireEncoding);
            logf("[smoke] done. bridge dispatches=%d queries=%d\n", router.dispatchCount, router.queryCount);

            return verdict(router);
        }
    }
}

int main(int argc, char *argv[]) {
    using namespace creact::smoke;

    if (takeFlag(argc, argv, "--list-backends")) return listBackends();

    if (argc < 2) {
        logf("Usage: %s <assets_root> [tick_count]\n", argv[0]);

        return 2;
    }

    const std::string assetsRoot = argv[1];
    const int ticks = argc >= 3 ? std::atoi(argv[2]) : kDefaultTicks;
    if (!bundlePresent(assetsRoot)) {
        logf("[smoke] SKIP: no app.bundle.js under %s. "
             "Pass the output directory of an app built with vite-plugin-creact.\n",
             assetsRoot.c_str());

        return kSkipExitCode;
    }

    if (!SDL_Init(0)) {
        logf("SDL_Init failed: %s\n", SDL_GetError());

        return 1;
    }

    const int exitCode = runHeadless(assetsRoot, ticks);
    SDL_Quit();

    return exitCode;
}
