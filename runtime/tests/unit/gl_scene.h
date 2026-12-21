#ifndef CREACT_TESTS_UNIT_GL_SCENE_H
#define CREACT_TESTS_UNIT_GL_SCENE_H

#include <doctest/doctest.h>

#include "hidden_gl_window.h"
#include "skipped_cases.h"

#include "render/backend/renderer.h"
#include "render/primitive_node.h"

#include <array>
#include <cstdlib>
#include <memory>
#include <string>
#include <utility>

#define CREACT_GL_OR_SKIP(gl) \
    test::HiddenGlWindow gl; \
    if (!gl.ready()) CREACT_SKIP_CASE(Gl, "no GL 3.3 core context available")

namespace creact::test {
    inline creact::PrimitiveNode glBox(float x, float y, float w, float h, creact::Color background) {
        creact::PrimitiveNode n;
        n.type = creact::PrimitiveType::Box;
        n.layout.x = x;
        n.layout.y = y;
        n.layout.w = w;
        n.layout.h = h;
        n.paint.background = background;

        return n;
    }

    inline void adopt(creact::PrimitiveNode &parent, creact::PrimitiveNode &child) {
        child.parent = &parent;
        parent.children.push_back(&child);
    }

    inline void renderFrame(const HiddenGlWindow &gl, creact::PrimitiveNode &root,
                            creact::IAssetSource *assets = nullptr) {
        creact::RendererOptions opts;
        opts.nativeWindow = gl.window();
        opts.assetSource = assets;
        std::unique_ptr<creact::IRendererBackend> backend = creact::createRendererGL(std::move(opts));
        std::string error;
        REQUIRE_MESSAGE(backend->init(&error), error);
        backend->resize(kGlWindowSize, kGlWindowSize, 1.0f);
        backend->prepare(&root, kGlWindowSize, kGlWindowSize);
        creact::FrameTarget target;
        target.width = kGlWindowSize;
        target.height = kGlWindowSize;
        REQUIRE(backend->submit(&root, target));
        backend->shutdown();
    }

    inline std::array<int, 3> pixelAt(const HiddenGlWindow &gl, int xFromLeft, int yFromTop) {
        return gl.pixel(xFromLeft, kGlWindowSize - 1 - yFromTop);
    }

    inline void checkPixel(const std::array<int, 3> &actual, const std::array<int, 3> &expected, int tolerance = 3) {
        INFO(actual[0] << "," << actual[1] << "," << actual[2]);
        for (size_t i = 0; i < 3; ++i) CHECK(std::abs(actual[i] - expected[i]) <= tolerance);
    }
}

#endif
