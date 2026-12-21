#ifndef CREACT_TESTS_UNIT_EFFECT_UNIFORMS_FIXTURE_H
#define CREACT_TESTS_UNIT_EFFECT_UNIFORMS_FIXTURE_H

#include "render/backend/effect_uniforms.h"

namespace creact::test {
    constexpr creact::EffectFrame kFrame{100, 50, 1.0f, 1.0f, false};
    constexpr creact::EffectTarget kWhole{0, 0, 100, 50};

    inline creact::EffectFrame scaled(float x, float y) {
        return creact::EffectFrame{100, 50, x, y, false};
    }

    inline creact::LayerEffect blurOf(float sigma) {
        creact::LayerEffect e;
        e.blur = sigma;

        return e;
    }

    inline creact::LayerEffect shadowOf(float dx, float dy, float sigma) {
        creact::LayerEffect e;
        e.shadow.present = true;
        e.shadow.dx = dx;
        e.shadow.dy = dy;
        e.shadow.sigma = sigma;
        e.shadow.color[2] = e.shadow.color[3] = 1.0f;

        return e;
    }
}

#endif
