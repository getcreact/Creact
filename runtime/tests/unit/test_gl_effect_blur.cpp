#include "gl_effects_fixture.h"
#include "gl_scene.h"
#include "render/backend/draw/draw_types.h"
#include "render/backend/effect_uniforms.h"
#include "render/backend/gl/effects.h"
#include "render/backend/gl/layer_targets.h"

#include <doctest/doctest.h>

#include <array>
#include <cstddef>
#include <cstdlib>

namespace creact::test {
    namespace {
        constexpr int kSize = kGlWindowSize;

        std::array<int, kSize> redRow(const EffectScene &scene, const HiddenGlWindow &gl, int y) {
            std::array<int, kSize> values{};
            for (int x = 0; x < kSize; ++x) values[size_t(x)] = scene.at(gl, x, y)[0];

            return values;
        }

        void whiteSquareOnClearTarget(const GLLayerTargets::Target &target, int side) {
            fillRect(target.framebuffer, ScissorRect{0, kSize - side, side, side}, {0, 0, 0, 0});
            glBindFramebuffer(GL_FRAMEBUFFER, target.framebuffer);
            glEnable(GL_SCISSOR_TEST);
            glScissor(16, 16, 16, 16);
            glClearColor(1, 1, 1, 1);
            glClear(GL_COLOR_BUFFER_BIT);
            glDisable(GL_SCISSOR_TEST);
        }
    }

    TEST_CASE("GL effect blur: a hard edge spreads into a Gaussian ramp, scaled by the device scale") {
        CREACT_GL_OR_SKIP(gl);
        for (const float scale: {1.0f, 2.0f}) {
            EffectScene scene;
            fillRect(scene.target.framebuffer, kWholeWindow, {0, 0, 0, 1});
            fillRect(scene.layer.framebuffer, ScissorRect{0, 0, 32, kSize}, {1, 1, 1, 1});
            GLEffectPass pass = scene.onTarget();
            pass.frame.scaleX = pass.frame.scaleY = scale;
            scene.effects.compositeLayer(pass, wholeWindowSurface(scene.layer),
                                         ClipRect{0, 0, kSize / scale, kSize / scale}, blurred(3.0f / scale));

            INFO("scale " << scale);
            checkPixel(scene.at(gl, 31, 32), {140, 140, 140}, 12);
            checkPixel(scene.at(gl, 32, 32), {115, 115, 115}, 12);
            checkPixel(scene.at(gl, 20, 32), {255, 255, 255}, 3);
            checkPixel(scene.at(gl, 44, 32), {0, 0, 0}, 3);
        }
    }

    TEST_CASE("GL effect blur: a blur under a quarter device pixel draws the layer unblurred") {
        CREACT_GL_OR_SKIP(gl);
        EffectScene scene;
        fillRect(scene.target.framebuffer, kWholeWindow, {0, 0, 0, 1});
        fillRect(scene.layer.framebuffer, ScissorRect{0, 0, 32, kSize}, {1, 1, 1, 1});
        scene.composite(blurred(0.2f));

        checkPixel(scene.at(gl, 31, 32), {255, 255, 255});
        checkPixel(scene.at(gl, 32, 32), {0, 0, 0});
    }

    TEST_CASE("GL effect blur: a large blur stays smooth instead of repeating a thin line") {
        CREACT_GL_OR_SKIP(gl);
        EffectScene scene;
        fillRect(scene.target.framebuffer, kWholeWindow, {0, 0, 0, 1});
        fillRect(scene.layer.framebuffer, ScissorRect{30, 0, 4, kSize}, {1, 1, 1, 1});
        scene.composite(blurred(30.0f));

        const std::array<int, kSize> values = redRow(scene, gl, 32);
        INFO(values[28] << " " << values[31] << " " << values[36] << " " << values[40] << " " << values[60]);
        CHECK(values[31] > 4);
        CHECK(values[31] < 40);
        CHECK(values[60] > 0);
        for (size_t x = 33; x + 1 < kSize; ++x) CHECK(values[x + 1] <= values[x] + 1);
        for (size_t x = 30; x > 0; --x) CHECK(values[x - 1] <= values[x] + 1);
    }

    TEST_CASE("GL effect blur: a blur on an offset layer target spreads the same on every side") {
        CREACT_GL_OR_SKIP(gl);
        EffectScene scene;
        fillRect(scene.target.framebuffer, kWholeWindow, {0, 0, 0, 1});
        const GLLayerTargets::Target small = scene.targets.acquire(48, 48);
        whiteSquareOnClearTarget(small, 48);
        const GLSurface layer{small.framebuffer, small.texture, EffectTarget{8, 8, 48, 48}, ScissorRect{8, 8, 48, 48}};
        scene.effects.compositeLayer(scene.onTarget(), layer, ClipRect{8, 8, 48, 48}, blurred(3.0f));

        const int left = scene.at(gl, 22, 32)[0];
        const int right = scene.at(gl, 41, 32)[0];
        const int up = scene.at(gl, 32, 22)[0];
        const int down = scene.at(gl, 32, 41)[0];
        INFO(left << " " << right << " " << up << " " << down);
        CHECK(left > 20);
        CHECK(std::abs(left - right) <= 3);
        CHECK(std::abs(up - down) <= 3);
        CHECK(std::abs(left - up) <= 3);
        scene.targets.giveBack(small);
    }
}
