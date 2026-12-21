#include "gl_effects_fixture.h"
#include "gl_scene.h"
#include "render/backend/draw/draw_types.h"

#include <doctest/doctest.h>

#include <array>

namespace creact::test {
    namespace {
        constexpr int kSize = kGlWindowSize;

        std::array<int, 3> blendedPixel(const HiddenGlWindow &gl, Rgba backdrop, Rgba source,
                                        const LayerEffect &effect) {
            EffectScene scene;
            fillRect(scene.target.framebuffer, kWholeWindow, backdrop);
            fillRect(scene.layer.framebuffer, kWholeWindow, source);
            scene.composite(effect);

            return scene.at(gl, 32, 32);
        }

        LayerEffect multiplyOverLayer() {
            LayerEffect effect = blended(BlendMode::Multiply);
            effect.overLayer = true;

            return effect;
        }
    }

    TEST_CASE("GL effect blending: a blend mode that reads the backdrop uses the W3C formula, and only where the layer is") {
        CREACT_GL_OR_SKIP(gl);
        EffectScene scene;
        fillRect(scene.target.framebuffer, kWholeWindow, {0.2f, 0.4f, 0.6f, 1.0f});
        fillRect(scene.layer.framebuffer, ScissorRect{0, 0, 32, kSize}, {1.0f, 0.5f, 0.0f, 1.0f});
        scene.composite(blended(BlendMode::Difference));

        checkPixel(scene.at(gl, 10, 10), {204, 26, 153});
        checkPixel(scene.at(gl, 50, 10), {51, 102, 153});
    }

    TEST_CASE("GL effect blending: luminosity takes the backdrop's hue with the source's luminosity") {
        CREACT_GL_OR_SKIP(gl);
        checkPixel(blendedPixel(gl, {0.5f, 0.5f, 0.5f, 1.0f}, {1.0f, 0.0f, 0.0f, 1.0f}, blended(BlendMode::Luminosity)),
                   {77, 77, 77});
    }

    TEST_CASE("GL effect blending: saturation of a red source over grey leaves the grey") {
        CREACT_GL_OR_SKIP(gl);
        checkPixel(blendedPixel(gl, {0.5f, 0.5f, 0.5f, 1.0f}, {1.0f, 0.0f, 0.0f, 1.0f}, blended(BlendMode::Saturation)),
                   {128, 128, 128});
    }

    TEST_CASE("GL effect blending: darken with a half transparent source keeps the darker channel") {
        CREACT_GL_OR_SKIP(gl);
        checkPixel(blendedPixel(gl, {0.2f, 0.8f, 0.5f, 1.0f}, {0.5f, 0.2f, 0.3f, 0.5f}, blended(BlendMode::Darken)),
                   {51, 153, 128});
    }

    TEST_CASE("GL effect blending: a colour matrix and opacity apply in the shader") {
        CREACT_GL_OR_SKIP(gl);
        LayerEffect effect = invertMatrix();
        effect.opacity = 0.5f;

        checkPixel(blendedPixel(gl, {0.0f, 0.0f, 0.0f, 1.0f}, {1.0f, 0.0f, 0.0f, 1.0f}, effect), {0, 128, 128});
    }

    TEST_CASE("GL effect blending: screen blends with the fixed-function equation") {
        CREACT_GL_OR_SKIP(gl);
        checkPixel(blendedPixel(gl, {0.5f, 0.0f, 0.0f, 1.0f}, {0.5f, 0.5f, 0.0f, 1.0f}, blended(BlendMode::Screen)),
                   {191, 128, 0});
    }

    TEST_CASE("GL effect blending: multiply over a transparent layer keeps the source colour") {
        CREACT_GL_OR_SKIP(gl);
        checkPixel(blendedPixel(gl, {0.0f, 0.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f, 1.0f}, multiplyOverLayer()),
                   {255, 0, 0});
    }

    TEST_CASE("GL effect blending: multiply over an opaque layer multiplies") {
        CREACT_GL_OR_SKIP(gl);
        checkPixel(blendedPixel(gl, {0.5f, 0.5f, 0.5f, 1.0f}, {1.0f, 0.0f, 0.0f, 1.0f}, multiplyOverLayer()),
                   {128, 0, 0});
    }
}
