#include "gl_scene.h"
#include "hidden_gl_window.h"
#include "render/backend/gl/layer_targets.h"

#include <doctest/doctest.h>

#include <cstdint>

namespace creact::test {
    namespace {
        constexpr int kSize = kGlWindowSize;

        using IsFramebufferProc = GLboolean(APIENTRY *)(GLuint);

        bool framebufferExists(GLuint framebuffer) {
            const auto isFramebuffer = reinterpret_cast<IsFramebufferProc>(glProcAddress("glIsFramebuffer"));

            return isFramebuffer(framebuffer) == GL_TRUE;
        }
    }

    TEST_CASE("GL layer targets: a target given back is reused for the same size, a busy one is not") {
        CREACT_GL_OR_SKIP(gl);
        GLLayerTargets targets;
        const GLLayerTargets::Target first = targets.acquire(kSize, kSize);
        const GLLayerTargets::Target second = targets.acquire(kSize, kSize);
        REQUIRE(first);
        REQUIRE(second);
        CHECK_FALSE(first == second);

        targets.giveBack(first);
        CHECK(targets.acquire(kSize, kSize) == first);
        CHECK(targets.acquire(kSize / 2, kSize / 2));
        CHECK(targets.size() == 3);
        targets.release();
    }

    TEST_CASE("GL layer targets: a target left idle for the pool's idle frames is deleted") {
        CREACT_GL_OR_SKIP(gl);
        GLLayerTargets targets;
        const GLLayerTargets::Target kept = targets.acquire(kSize, kSize);
        const GLLayerTargets::Target idle = targets.acquire(kSize / 2, kSize / 2);
        REQUIRE(kept);
        REQUIRE(idle);

        targets.endFrame();
        for (uint32_t i = 0; i < LayerPool<GLLayerTargets::Target>::kIdleFrames; ++i) {
            CHECK(targets.acquire(kSize, kSize) == kept);
            targets.endFrame();
        }

        CHECK(framebufferExists(kept.framebuffer));
        CHECK_FALSE(framebufferExists(idle.framebuffer));
        CHECK(targets.size() == 1);
        targets.release();
    }

    TEST_CASE("GL layer targets: a cleared target comes back transparent over its whole size") {
        CREACT_GL_OR_SKIP(gl);
        GLLayerTargets targets;
        const GLLayerTargets::Target target = targets.acquire(kSize, kSize);
        REQUIRE(target);
        glBindFramebuffer(GL_FRAMEBUFFER, target.framebuffer);
        glDisable(GL_SCISSOR_TEST);
        glClearColor(1.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        targets.giveBack(target);

        REQUIRE(targets.cleared(kSize, kSize) == target);
        glBindFramebuffer(GL_FRAMEBUFFER, target.framebuffer);
        CHECK(gl.pixel(8, kSize - 1 - 8)[0] == 0);
        CHECK(gl.pixel(kSize - 2, 1)[0] == 0);
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        targets.release();
    }
}
