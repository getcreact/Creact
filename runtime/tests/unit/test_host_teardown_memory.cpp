#include "allocation_counter.h"
#include "assets/asset_names.h"
#include "creact/creact.h"
#include "creact/creact.hpp"
#include "gif_fixtures.h"
#include "hidden_gl_window.h"
#include "memory_host.h"
#include "render/backend/text/system_font_index.h"
#include "skipped_cases.h"

#include <doctest/doctest.h>

#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace creact::test {
    namespace {
        constexpr int kCycles = 4;
        constexpr int kFramesPerHost = 12;
        constexpr long long kProcessCacheAllocations = 32;

        constexpr const char *kBusyBundle =
            "var e = __cr_engine;"
            "var root = e.createPrimitive('box', '{\"width\":320,\"height\":240}');"
            "var label = e.createPrimitive('text', '{\"fontSize\":18,\"text\":\"Hosts come and go\"}');"
            "var headline = e.createPrimitive('text', '{\"fontSize\":44,\"text\":\"ABCxyz 0\"}');"
            "var picture = e.createPrimitive('image', '{\"width\":24,\"height\":24,\"src\":\"spinner.gif\"}');"
            "var layer = e.createPrimitive('box', '{\"width\":120,\"height\":60,\"opacity\":0.5,"
            "\"filter\":\"blur(2px)\",\"boxShadow\":\"0px 2px 4px #000000\",\"backgroundColor\":\"#3366ff\"}');"
            "var inLayer = e.createPrimitive('text', '{\"fontSize\":14,\"text\":\"inside a layer\"}');"
            "e.appendChild(layer, inLayer);"
            "e.appendChild(root, label);"
            "e.appendChild(root, headline);"
            "e.appendChild(root, picture);"
            "e.appendChild(root, layer);"
            "e.setRoot(root);"
            "var frame = 0;"
            "function step() {"
            "  frame += 1;"
            "  e.setProps(headline, JSON.stringify({text: 'ABCxyz ' + frame}));"
            "  e.setProps(layer, JSON.stringify({opacity: 0.25 + (frame % 4) / 8}));"
            "  requestAnimationFrame(step);"
            "}"
            "requestAnimationFrame(step);";

        std::string spinnerGif() {
            const std::vector<GifColor> palette{{255, 0, 0}, {0, 0, 255}};
            const GifFrameSpec first{0, 0, 8, 8, std::vector<uint8_t>(64, 0), 2};
            const GifFrameSpec second{0, 0, 8, 8, std::vector<uint8_t>(64, 1), 2};

            return buildGif(8, 8, palette, {first, second});
        }

        std::map<std::string, std::string> busyAppFiles() {
            return {{creact::asset_names::kBundle, kBusyBundle}, {"spinner.gif", spinnerGif()}};
        }

        void runHeadlessHost(MemoryAssets &assets) {
            RecordingRouter router;
            creact::Host host(hostInfo(&assets, &router));
            REQUIRE(host.ok());
            for (int frame = 0; frame < kFramesPerHost; ++frame) settle(host);
        }

        void runGlHost(MemoryAssets &assets, const HiddenGlWindow &gl) {
            RecordingRouter router;
            creact::Host::CreateInfo info = hostInfo(&assets, &router);
            info.backend = CREACT_RENDER_BACKEND_OPENGL;
            info.nativeWindow = gl.window();
            creact::Host host(std::move(info));
            REQUIRE(host.ok());
            for (int frame = 0; frame < kFramesPerHost; ++frame) {
                settle(host);
                host.renderFrame(kGlWindowSize, kGlWindowSize);
            }
        }

        void warmUpGlDriverCaches(MemoryAssets &assets, const HiddenGlWindow &gl) {
            runGlHost(assets, gl);
        }

        template<typename RunHost>
        std::vector<long long> liveAllocationsAfterEachHost(RunHost runHost) {
            std::vector<long long> live;
            live.reserve(kCycles);
            for (int cycle = 0; cycle < kCycles; ++cycle) {
                runHost();
                live.push_back(liveAllocations());
            }

            return live;
        }

        void checkEveryHostFreedItsMemory(long long before, const std::vector<long long> &live) {
            INFO("live allocations before the first host: " << before);
            CHECK(live.front() - before <= kProcessCacheAllocations);
            for (size_t cycle = 1; cycle < live.size(); ++cycle) {
                INFO("host " << cycle + 1 << " of " << live.size());
                CHECK(live[cycle] == live.front());
            }
        }
    }

    TEST_CASE("host teardown: hosts created and destroyed one after another give back everything they allocated") {
        MemoryAssets assets(busyAppFiles());
        systemFontIndex().finishScan();
        const long long before = liveAllocations();

        checkEveryHostFreedItsMemory(before, liveAllocationsAfterEachHost([&] { runHeadlessHost(assets); }));
    }

    TEST_CASE("host teardown: rendering hosts created and destroyed one after another give back everything they allocated") {
        HiddenGlWindow gl;
        if (!gl.ready()) CREACT_SKIP_CASE(Gl, "no GL 3.3 core context available");

        MemoryAssets assets(busyAppFiles());
        warmUpGlDriverCaches(assets, gl);
        systemFontIndex().finishScan();
        const long long before = liveAllocations();

        checkEveryHostFreedItsMemory(before, liveAllocationsAfterEachHost([&] { runGlHost(assets, gl); }));
    }
}
