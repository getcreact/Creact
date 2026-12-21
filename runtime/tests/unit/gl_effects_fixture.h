#ifndef CREACT_TESTS_UNIT_GL_EFFECTS_FIXTURE_H
#define CREACT_TESTS_UNIT_GL_EFFECTS_FIXTURE_H

#include "hidden_gl_window.h"
#include "render/backend/draw/draw_types.h"
#include "render/backend/effect_uniforms.h"
#include "render/backend/gl/effects.h"
#include "render/backend/gl/layer_targets.h"
#include "render/backend/scissor_stack.h"

#include <array>

namespace creact::test {
    struct Rgba {
        float r, g, b, a;
    };

    constexpr creact::ScissorRect kWholeWindow{0, 0, kGlWindowSize, kGlWindowSize};
    constexpr creact::ClipRect kWholeWindowBounds{0, 0, float(kGlWindowSize), float(kGlWindowSize)};

    inline void fillRect(GLuint framebuffer, const creact::ScissorRect &rect, Rgba color) {
        glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
        glEnable(GL_SCISSOR_TEST);
        glScissor(rect.x, kGlWindowSize - rect.y - rect.h, rect.w, rect.h);
        glClearColor(color.r, color.g, color.b, color.a);
        glClear(GL_COLOR_BUFFER_BIT);
        glDisable(GL_SCISSOR_TEST);
    }

    inline creact::GLSurface wholeWindowSurface(const creact::GLLayerTargets::Target &target) {
        return creact::GLSurface{
            target.framebuffer, target.texture, creact::EffectTarget{0, 0, kGlWindowSize, kGlWindowSize}, kWholeWindow
        };
    }

    struct EffectScene {
        creact::GLLayerTargets targets;
        creact::GLEffects effects;
        creact::GLLayerTargets::Target layer;
        creact::GLLayerTargets::Target target;

        EffectScene() {
            layer = targets.acquire(kGlWindowSize, kGlWindowSize);
            target = targets.acquire(kGlWindowSize, kGlWindowSize);
            fillRect(layer.framebuffer, kWholeWindow, {0, 0, 0, 0});
        }

        ~EffectScene() {
            effects.release();
            targets.release();
        }

        EffectScene(const EffectScene &) = delete;

        EffectScene &operator=(const EffectScene &) = delete;

        creact::GLEffectPass onTarget() const {
            return creact::GLEffectPass{
                creact::EffectFrame{kGlWindowSize, kGlWindowSize, 1.0f, 1.0f, true}, kWholeWindow,
                wholeWindowSurface(target)
            };
        }

        void composite(const creact::LayerEffect &effect, const creact::ClipRect &bounds = kWholeWindowBounds) {
            effects.compositeLayer(onTarget(), wholeWindowSurface(layer), bounds, effect);
        }

        void backdropOfTarget(const creact::LayerEffect &effect, const creact::ClipRect &bounds) {
            effects.backdrop(onTarget(), wholeWindowSurface(target), bounds, effect);
        }

        std::array<int, 3> at(const HiddenGlWindow &gl, int x, int y) const {
            glBindFramebuffer(GL_FRAMEBUFFER, target.framebuffer);
            const std::array<int, 3> pixel = gl.pixel(x, kGlWindowSize - 1 - y);
            glBindFramebuffer(GL_FRAMEBUFFER, 0);

            return pixel;
        }
    };

    inline creact::LayerEffect invertMatrix() {
        creact::LayerEffect effect;
        effect.colorMatrix = true;
        constexpr float kInvert[20] = {-1, 0, 0, 0, 1, 0, -1, 0, 0, 1, 0, 0, -1, 0, 1, 0, 0, 0, 1, 0};
        for (int i = 0; i < 20; ++i) effect.matrix[i] = kInvert[i];

        return effect;
    }

    inline creact::LayerEffect blurred(float sigma) {
        creact::LayerEffect effect;
        effect.blur = sigma;

        return effect;
    }

    inline creact::LayerEffect blended(creact::BlendMode mode) {
        creact::LayerEffect effect;
        effect.blend = mode;

        return effect;
    }

    inline void maskCentered(creact::LayerEffect &effect, creact::MaskKind kind, float halfW, float halfH) {
        effect.mask.kind = kind;
        effect.mask.toLocal[4] = -kGlWindowSize / 2.0f;
        effect.mask.toLocal[5] = -kGlWindowSize / 2.0f;
        effect.mask.half[0] = halfW;
        effect.mask.half[1] = halfH;
    }
}

#endif
