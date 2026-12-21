#include "gl_effects_fixture.h"
#include "gl_scene.h"
#include "render/backend/draw/draw_types.h"
#include "render/backend/effect_uniforms.h"
#include "render/backend/gl/effects.h"
#include "render/backend/gl/layer_targets.h"

#include <doctest/doctest.h>

namespace creact::test {
    namespace {
        constexpr int kSize = kGlWindowSize;
        constexpr ScissorRect kLeftHalf{0, 0, kSize / 2, kSize};
        constexpr GLenum kActiveTextureQuery = 0x84E0;
        constexpr GLenum kBlendSrcRgbQuery = 0x80C9;
        constexpr GLenum kBlendDstRgbQuery = 0x80C8;

        GLEffectPass clippedToLeftHalf(const EffectScene &scene) {
            GLEffectPass pass = scene.onTarget();
            pass.scissor = kLeftHalf;

            return pass;
        }

        GLint integerState(GLenum query) {
            GLint value = 0;
            glGetIntegerv(query, &value);

            return value;
        }

        void checkStateLeftFor(const EffectScene &scene) {
            CHECK(GLuint(integerState(GL_FRAMEBUFFER_BINDING)) == scene.target.framebuffer);
            CHECK(glIsEnabled(GL_BLEND));
            CHECK(integerState(kActiveTextureQuery) == GL_TEXTURE0);
            CHECK(integerState(kBlendSrcRgbQuery) == GL_ONE);
            CHECK(integerState(kBlendDstRgbQuery) == GL_ONE_MINUS_SRC_ALPHA);
        }
    }

    TEST_CASE("GL effects: a composite draws nothing outside the pass scissor") {
        CREACT_GL_OR_SKIP(gl);
        for (const LayerEffect &effect: {LayerEffect{}, blurred(2.0f), blended(BlendMode::Difference)}) {
            EffectScene scene;
            fillRect(scene.target.framebuffer, kWholeWindow, {0.2f, 0.2f, 0.2f, 1.0f});
            fillRect(scene.layer.framebuffer, kWholeWindow, {1, 0, 0, 1});
            scene.effects.compositeLayer(clippedToLeftHalf(scene), wholeWindowSurface(scene.layer), kWholeWindowBounds,
                                         effect);

            checkPixel(scene.at(gl, 48, 32), {51, 51, 51});
            CHECK(scene.at(gl, 16, 32)[0] > 190);
        }
    }

    TEST_CASE("GL effects: a backdrop draws nothing outside the pass scissor") {
        CREACT_GL_OR_SKIP(gl);
        EffectScene scene;
        fillRect(scene.target.framebuffer, kWholeWindow, {1, 0, 0, 1});
        scene.effects.backdrop(clippedToLeftHalf(scene), wholeWindowSurface(scene.target), kWholeWindowBounds,
                               invertMatrix());

        checkPixel(scene.at(gl, 16, 32), {0, 255, 255});
        checkPixel(scene.at(gl, 48, 32), {255, 0, 0});
    }

    TEST_CASE("GL effects: calls that cover nothing leave the target untouched") {
        CREACT_GL_OR_SKIP(gl);
        EffectScene scene;
        fillRect(scene.target.framebuffer, kWholeWindow, {0.5f, 0.5f, 0.5f, 1.0f});
        fillRect(scene.layer.framebuffer, kWholeWindow, {1, 0, 0, 1});
        scene.effects.compositeLayer(scene.onTarget(), GLSurface{}, kWholeWindowBounds, LayerEffect{});
        scene.composite(LayerEffect{}, ClipRect{100, 100, 20, 20});
        GLEffectPass empty = scene.onTarget();
        empty.frame.width = 0;
        empty.frame.height = 0;
        scene.effects.compositeLayer(empty, wholeWindowSurface(scene.layer), kWholeWindowBounds, LayerEffect{});
        scene.effects.backdrop(empty, wholeWindowSurface(scene.target), kWholeWindowBounds, invertMatrix());

        checkPixel(scene.at(gl, 32, 32), {128, 128, 128});
    }

    TEST_CASE("GL effects: every call leaves the target bound, normal blending on and texture unit 0 active") {
        CREACT_GL_OR_SKIP(gl);
        EffectScene scene;
        fillRect(scene.layer.framebuffer, kWholeWindow, {1, 0, 0, 1});
        for (const LayerEffect &effect:
             {LayerEffect{}, blurred(2.0f), blurred(40.0f), blended(BlendMode::Difference)}) {
            scene.composite(effect);
            checkStateLeftFor(scene);
            scene.backdropOfTarget(effect, kWholeWindowBounds);
            checkStateLeftFor(scene);
        }

        scene.effects.compositeLayer(scene.onTarget(), GLSurface{}, kWholeWindowBounds, LayerEffect{});
        checkStateLeftFor(scene);
    }

    TEST_CASE("GL effects: after release the next call rebuilds the program and scratch targets") {
        CREACT_GL_OR_SKIP(gl);
        EffectScene scene;
        fillRect(scene.target.framebuffer, kWholeWindow, {0, 0, 0, 1});
        fillRect(scene.layer.framebuffer, kWholeWindow, {1, 1, 1, 1});
        scene.composite(blurred(2.0f));
        scene.effects.release();
        fillRect(scene.target.framebuffer, kWholeWindow, {0, 0, 0, 1});
        scene.composite(blurred(2.0f));

        checkPixel(scene.at(gl, 32, 32), {255, 255, 255});
    }

    TEST_CASE("GL effects: idle frames free the scratch targets and the next blur brings them back") {
        CREACT_GL_OR_SKIP(gl);
        EffectScene scene;
        fillRect(scene.target.framebuffer, kWholeWindow, {0, 0, 0, 1});
        fillRect(scene.layer.framebuffer, kWholeWindow, {1, 1, 1, 1});
        scene.composite(blurred(2.0f));
        scene.effects.endFrame();
        for (int i = 0; i < GLEffects::kScratchIdleFrames; ++i) scene.effects.endFrame();
        fillRect(scene.target.framebuffer, kWholeWindow, {0, 0, 0, 1});
        scene.composite(blurred(40.0f));
        scene.effects.endFrame();

        checkPixel(scene.at(gl, 32, 32), {255, 255, 255});
    }

    TEST_CASE("GL effects: a layer target smaller than the frame composites at its own origin") {
        CREACT_GL_OR_SKIP(gl);
        EffectScene scene;
        fillRect(scene.target.framebuffer, kWholeWindow, {0, 0, 1, 1});
        const GLLayerTargets::Target small = scene.targets.acquire(32, 32);
        glBindFramebuffer(GL_FRAMEBUFFER, small.framebuffer);
        glClearColor(1, 0, 0, 1);
        glClear(GL_COLOR_BUFFER_BIT);
        const GLSurface layer{
            small.framebuffer, small.texture, EffectTarget{16, 8, 32, 32}, ScissorRect{16, 8, 32, 32}
        };
        scene.effects.compositeLayer(scene.onTarget(), layer, ClipRect{16, 8, 32, 32}, invertMatrix());

        checkPixel(scene.at(gl, 17, 9), {0, 255, 255});
        checkPixel(scene.at(gl, 47, 39), {0, 255, 255});
        checkPixel(scene.at(gl, 15, 20), {0, 0, 255});
        checkPixel(scene.at(gl, 30, 41), {0, 0, 255});
        scene.targets.giveBack(small);
    }
}
