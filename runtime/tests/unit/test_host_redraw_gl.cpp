#include "assets/asset_names.h"
#include "creact/creact.h"
#include "hidden_gl_window.h"
#include "memory_host.h"
#include "skipped_cases.h"

#include <doctest/doctest.h>

#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <utility>

namespace creact::test {
    namespace {
        constexpr const char *kImageBundle =
            "var h = __cr_engine.createPrimitive('image', '{\"width\":20,\"height\":20,\"src\":\"photo.png\"}');"
            "__cr_engine.setRoot(h);";

        constexpr const char *kHugeTextBundle =
            "var h = __cr_engine.createPrimitive('text', "
            "'{\"fontSize\":600,\"text\":\"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz\"}');"
            "__cr_engine.setRoot(h);";

        struct GlHost {
            HiddenGlWindow gl;
            MemoryAssets assets;
            RecordingRouter router;
            std::function<void()> onResolveTexture;
            std::unique_ptr<creact::Host> host;

            explicit GlHost(const char *bundle) : assets({{creact::asset_names::kBundle, bundle}}) {
                if (!gl.ready()) return;

                creact::Host::CreateInfo ci = hostInfo(&assets, &router);
                ci.backend = CREACT_RENDER_BACKEND_OPENGL;
                ci.nativeWindow = gl.window();
                ci.resolveGLTexture = [this](const std::string &) -> uintptr_t {
                    if (onResolveTexture) onResolveTexture();

                    return 0;
                };
                host = std::make_unique<creact::Host>(std::move(ci));
            }

            void frame() {
                settle(*host);
                host->renderFrame(320, 240);
            }
        };
    }

    TEST_CASE("host redraw on GL: a redraw requested while a frame renders survives that frame") {
        GlHost h(kImageBundle);
        if (!h.host) CREACT_SKIP_CASE(Gl, "no GL 3.3 core context available");

        REQUIRE(h.host->ok());
        h.frame();
        h.onResolveTexture = [&] { h.host->requestRedraw(); };

        h.host->requestRedraw();
        h.frame();

        CHECK(h.host->needsRedraw());
    }

    TEST_CASE("host redraw on GL: invalidating a texture from C asks for a redraw") {
        GlHost h(kImageBundle);
        if (!h.host) CREACT_SKIP_CASE(Gl, "no GL 3.3 core context available");

        REQUIRE(h.host->ok());
        h.frame();
        REQUIRE_FALSE(h.host->needsRedraw());

        creact_host_invalidate_texture(h.host->raw(), "photo.png");

        CHECK(h.host->needsRedraw());
    }

    TEST_CASE("host redraw on GL: a frame whose glyphs overflowed the atlas asks for another frame") {
        GlHost h(kHugeTextBundle);
        if (!h.host) CREACT_SKIP_CASE(Gl, "no GL 3.3 core context available");

        REQUIRE(h.host->ok());
        h.frame();

        CHECK(h.host->needsRedraw());
    }
}
