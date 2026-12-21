#include "gl_effects_fixture.h"
#include "gl_scene.h"
#include "render/backend/draw/draw_types.h"
#include "render/backend/effect_uniforms.h"
#include "render/backend/gl/effects.h"

#include <doctest/doctest.h>

#include <array>
#include <utility>

namespace creact::test {
    namespace {
        constexpr int kSize = kGlWindowSize;
        constexpr ClipRect kCentredBox{16, 16, 32, 32};

        void redLeftBlueRight(const EffectScene &scene) {
            fillRect(scene.target.framebuffer, ScissorRect{0, 0, 32, kSize}, {1, 0, 0, 1});
            fillRect(scene.target.framebuffer, ScissorRect{32, 0, 32, kSize}, {0, 0, 1, 1});
        }

        LayerEffect inCentredRoundedBox(LayerEffect effect) {
            maskCentered(effect, MaskKind::RoundedRect, 16.0f, 16.0f);

            return effect;
        }
    }

    TEST_CASE("GL effect backdrop: a colour matrix filters what is under it, inside its rounded box only") {
        CREACT_GL_OR_SKIP(gl);
        EffectScene scene;
        redLeftBlueRight(scene);
        scene.backdropOfTarget(inCentredRoundedBox(invertMatrix()), kCentredBox);

        checkPixel(scene.at(gl, 20, 32), {0, 255, 255});
        checkPixel(scene.at(gl, 44, 32), {255, 255, 0});
        checkPixel(scene.at(gl, 8, 32), {255, 0, 0});
        checkPixel(scene.at(gl, 32, 8), {0, 0, 255});
    }

    TEST_CASE("GL effect backdrop: a blur mixes what is under it, inside its rounded box only") {
        CREACT_GL_OR_SKIP(gl);
        EffectScene scene;
        redLeftBlueRight(scene);
        scene.backdropOfTarget(inCentredRoundedBox(blurred(4.0f)), kCentredBox);

        const std::array<int, 3> edge = scene.at(gl, 32, 32);
        CHECK(edge[0] > 60);
        CHECK(edge[0] < 190);
        CHECK(edge[2] > 60);
        checkPixel(scene.at(gl, 16, 16), {255, 0, 0}, 4);
        checkPixel(scene.at(gl, 8, 32), {255, 0, 0});
    }

    TEST_CASE("GL effect backdrop: a backdrop can read a framebuffer other than the one it draws into") {
        CREACT_GL_OR_SKIP(gl);
        EffectScene scene;
        fillRect(scene.target.framebuffer, kWholeWindow, {0, 0, 0, 0});
        fillRect(scene.layer.framebuffer, kWholeWindow, {1, 0, 0, 1});
        scene.effects.backdrop(scene.onTarget(), wholeWindowSurface(scene.layer), kWholeWindowBounds, invertMatrix());

        checkPixel(scene.at(gl, 32, 32), {0, 255, 255});
    }

    TEST_CASE("GL effect backdrop: a backdrop on its own framebuffer keeps a flat colour, with and without a blur") {
        CREACT_GL_OR_SKIP(gl);
        for (const LayerEffect &effect: {LayerEffect{}, blurred(3.0f), blurred(40.0f)}) {
            EffectScene scene;
            fillRect(scene.target.framebuffer, kWholeWindow, {0.2f, 0.4f, 0.6f, 1.0f});
            scene.backdropOfTarget(effect, ClipRect{8, 8, 48, 48});

            INFO("blur " << effect.blur);
            checkPixel(scene.at(gl, 8, 8), {51, 102, 153});
            checkPixel(scene.at(gl, 32, 32), {51, 102, 153});
            checkPixel(scene.at(gl, 55, 55), {51, 102, 153});
        }
    }

    TEST_CASE("GL effect backdrop: a large blur over the host framebuffer reads no stale scratch pixels at its edges") {
        CREACT_GL_OR_SKIP(gl);
        EffectScene scene;
        fillRect(scene.layer.framebuffer, kWholeWindow, {1, 0, 0, 1});
        scene.composite(blurred(40.0f));
        fillRect(scene.target.framebuffer, kWholeWindow, {0, 0, 1, 1});
        const GLSurface hostLike{scene.target.framebuffer, 0, EffectTarget{0, 0, kSize, kSize}, kWholeWindow};
        scene.effects.backdrop(scene.onTarget(), hostLike, ClipRect{5, 7, 41, 37}, blurred(40.0f));

        for (const auto &[x, y]: {std::pair{5, 7}, std::pair{45, 43}, std::pair{20, 20}, std::pair{45, 7}}) {
            INFO(x << "," << y);
            checkPixel(scene.at(gl, x, y), {0, 0, 255});
        }
    }
}
