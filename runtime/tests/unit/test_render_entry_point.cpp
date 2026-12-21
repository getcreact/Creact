#include <doctest/doctest.h>

#include "render/backend/renderer.h"
#include "render/primitive_node.h"

#include <string_view>

namespace creact::test {
    namespace {
        Renderer::Options optionsFor(Renderer::Backend backend) {
            Renderer::Options opts;
            opts.backend = backend;

            return opts;
        }

        bool mentions(const char *haystack, std::string_view needle) {
            return haystack && std::string_view(haystack).find(needle) != std::string_view::npos;
        }
    }

#if defined(CREACT_BACKEND_SDL3GPU)

    TEST_CASE("render entry point: render frame on the SDL3 GPU backend never draws") {
        PrimitiveNode root;
        Renderer renderer(optionsFor(Renderer::Backend::SDL3GPU));
        REQUIRE(renderer.activeBackend() == Renderer::Backend::SDL3GPU);

        for (int frame = 0; frame < 3; ++frame) CHECK_FALSE(renderer.renderFrame(&root, 1280, 720));
    }

    TEST_CASE("render entry point: the SDL3 GPU backend names render into as the call that would have worked") {
        Renderer renderer(optionsFor(Renderer::Backend::SDL3GPU));

        const char *msg = renderer.entryPointMismatch(nullptr, nullptr);
        REQUIRE(msg != nullptr);
        CHECK(mentions(msg, "renderFrame() draws nothing on the SDL3 GPU backend"));
        CHECK(mentions(msg, "renderInto(commandBuffer, colorTarget, w, h)"));
        CHECK(mentions(msg, "creact_host_render_into"));

        int commandBuffer = 0;
        int colorTarget = 0;
        CHECK(renderer.entryPointMismatch(&commandBuffer, &colorTarget) == nullptr);
        CHECK(renderer.entryPointMismatch(&commandBuffer, nullptr) != nullptr);
        CHECK(renderer.entryPointMismatch(nullptr, &colorTarget) != nullptr);
    }

#endif

#if defined(CREACT_BACKEND_OPENGL)

    TEST_CASE("render entry point: render into on the OpenGL backend never draws") {
        PrimitiveNode root;
        Renderer renderer(optionsFor(Renderer::Backend::OpenGL));
        REQUIRE(renderer.activeBackend() == Renderer::Backend::OpenGL);

        int commandBuffer = 0;
        int colorTarget = 0;
        for (int frame = 0; frame < 3; ++frame) {
            CHECK_FALSE(renderer.renderInto(&root, &commandBuffer, &colorTarget, 1280, 720));
        }
    }

    TEST_CASE("render entry point: the OpenGL backend names render frame when handed a command buffer") {
        Renderer renderer(optionsFor(Renderer::Backend::OpenGL));

        CHECK(renderer.entryPointMismatch(nullptr, nullptr) == nullptr);

        int commandBuffer = 0;
        int colorTarget = 0;
        const char *msg = renderer.entryPointMismatch(&commandBuffer, &colorTarget);
        REQUIRE(msg != nullptr);
        CHECK(mentions(msg, "renderInto() draws nothing on the OpenGL backend"));
        CHECK(mentions(msg, "renderFrame(w, h)"));
        CHECK(mentions(msg, "creact_host_render_frame"));
        CHECK(renderer.entryPointMismatch(&commandBuffer, nullptr) != nullptr);
    }

    TEST_CASE("render entry point: an OpenGL renderer that was never resized reports it drew nothing") {
        PrimitiveNode root;
        Renderer renderer(optionsFor(Renderer::Backend::OpenGL));

        CHECK_FALSE(renderer.renderFrame(&root, 0, 0));
    }

#endif

    TEST_CASE("render entry point: a renderer that was never initialized never claims it drew") {
        PrimitiveNode root;
        Renderer renderer(optionsFor(Renderer::Backend::Auto));

        int commandBuffer = 0;
        int colorTarget = 0;
        CHECK_FALSE(renderer.renderFrame(&root, 1280, 720));
        CHECK_FALSE(renderer.renderInto(&root, &commandBuffer, &colorTarget, 1280, 720));
    }
}
