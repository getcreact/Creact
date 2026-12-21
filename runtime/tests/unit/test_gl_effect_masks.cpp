#include "gl_effects_fixture.h"
#include "gl_scene.h"
#include "render/backend/draw/draw_types.h"
#include "render/backend/gl/effects.h"

#include <doctest/doctest.h>

#include <array>

namespace creact::test {
    namespace {
        constexpr int kSize = kGlWindowSize;
        constexpr Rgba kBlack{0, 0, 0, 1};
        constexpr Rgba kGreen{0, 1, 0, 1};
        constexpr std::array<int, 3> kBlackPixel{0, 0, 0};
        constexpr std::array<int, 3> kGreenPixel{0, 255, 0};

        void compositeGreenOverBlack(EffectScene &scene, const LayerEffect &effect) {
            fillRect(scene.target.framebuffer, kWholeWindow, kBlack);
            fillRect(scene.layer.framebuffer, kWholeWindow, kGreen);
            scene.composite(effect);
        }

        LayerEffect squareTracedTwice(MaskKind fillRule) {
            LayerEffect effect;
            effect.mask.kind = fillRule;
            constexpr float kSquare[4][2] = {{8, 8}, {56, 8}, {56, 56}, {8, 56}};
            for (int lap = 0; lap < 2; ++lap) {
                for (const auto &corner: kSquare) {
                    effect.mask.points[effect.mask.pointCount][0] = corner[0];
                    effect.mask.points[effect.mask.pointCount][1] = corner[1];
                    ++effect.mask.pointCount;
                }
            }

            return effect;
        }

        GLEffectPass insideRoundedAncestor(const EffectScene &scene) {
            GLEffectPass pass = scene.onTarget();
            const float half = kSize / 2.0f;
            pass.clip.info[0] = 1.0f;
            pass.clip.matrix[0][0] = pass.clip.matrix[0][3] = 1.0f;
            pass.clip.offset[0][0] = pass.clip.offset[0][1] = -half;
            pass.clip.offset[0][2] = pass.clip.offset[0][3] = half;
            for (float &radius: pass.clip.radii[0]) radius = half;

            return pass;
        }
    }

    TEST_CASE("GL effect masks: a composite inside a rounded ancestor clip leaves the clipped corners untouched") {
        CREACT_GL_OR_SKIP(gl);
        EffectScene scene;
        fillRect(scene.target.framebuffer, kWholeWindow, {0.0f, 0.0f, 0.0f, 1.0f});
        fillRect(scene.layer.framebuffer, kWholeWindow, {1.0f, 1.0f, 1.0f, 1.0f});
        scene.effects.compositeLayer(insideRoundedAncestor(scene), wholeWindowSurface(scene.layer), kWholeWindowBounds,
                                     LayerEffect{});

        checkPixel(scene.at(gl, 2, 2), {0, 0, 0});
        checkPixel(scene.at(gl, 32, 32), {255, 255, 255});
    }

    TEST_CASE("GL effect masks: an ellipse mask keeps only what is inside the ellipse") {
        CREACT_GL_OR_SKIP(gl);
        EffectScene scene;
        LayerEffect effect;
        maskCentered(effect, MaskKind::Ellipse, 24.0f, 12.0f);
        compositeGreenOverBlack(scene, effect);

        checkPixel(scene.at(gl, 32, 32), kGreenPixel);
        checkPixel(scene.at(gl, 50, 32), kGreenPixel);
        checkPixel(scene.at(gl, 32, 50), kBlackPixel);
        checkPixel(scene.at(gl, 2, 2), kBlackPixel);
    }

    TEST_CASE("GL effect masks: a rounded rect mask cuts only the rounded corner") {
        CREACT_GL_OR_SKIP(gl);
        EffectScene scene;
        LayerEffect effect;
        maskCentered(effect, MaskKind::RoundedRect, 32.0f, 32.0f);
        effect.mask.radii[0] = 32.0f;
        compositeGreenOverBlack(scene, effect);

        checkPixel(scene.at(gl, 2, 2), kBlackPixel);
        checkPixel(scene.at(gl, 61, 2), kGreenPixel);
        checkPixel(scene.at(gl, 61, 61), kGreenPixel);
    }

    TEST_CASE("GL effect masks: a polygon traced twice is filled under nonzero and empty under evenodd") {
        CREACT_GL_OR_SKIP(gl);
        for (const MaskKind rule: {MaskKind::PolygonNonZero, MaskKind::PolygonEvenOdd}) {
            EffectScene scene;
            compositeGreenOverBlack(scene, squareTracedTwice(rule));

            INFO("nonzero " << (rule == MaskKind::PolygonNonZero));
            checkPixel(scene.at(gl, 32, 32), rule == MaskKind::PolygonNonZero ? kGreenPixel : kBlackPixel);
            checkPixel(scene.at(gl, 2, 32), kBlackPixel);
        }
    }
}
