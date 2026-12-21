#ifndef CREACT_RENDER_BACKEND_EFFECT_UNIFORMS_H
#define CREACT_RENDER_BACKEND_EFFECT_UNIFORMS_H

#include "render/backend/draw/draw_types.h"
#include "render/backend/effect_geometry.h"

namespace creact {
    struct EffectUniforms {
        float info[4] = {};
        float frame[4] = {};
        float offset[4] = {};
        float params[4] = {};
        float blur[4] = {};
        float clampRect[4] = {};
        float matrix[5][4] = {};
        float maskMatrix[4] = {};
        float maskOffset[4] = {};
        float maskRadii[4] = {};
        float points[kMaxMaskPoints / 2][4] = {};
        float shadowColor[4] = {};
        float shadowOffset[4] = {};
        ClipUniforms clip;
    };

    static_assert(sizeof(EffectUniforms) == 16 * (6 + 5 + 3 + kMaxMaskPoints / 2 + 2) + sizeof(ClipUniforms));

    enum class BlurAxis { Horizontal, Vertical };

    constexpr float kEffectModeBlur = 0.0f;
    constexpr float kEffectModeComposite = 1.0f;
    constexpr float kEffectModeShadow = 2.0f;

    EffectUniforms blurPassUniforms(const EffectFrame &frame, const ScissorRect &region, BlurAxis axis, float sigma);

    EffectUniforms compositeUniforms(const EffectFrame &frame, const LayerEffect &effect, const EffectTarget &source,
                                     const EffectTarget &dest, bool blendInShader, const ClipUniforms &clip);

    EffectUniforms shadowUniforms(const EffectFrame &frame, const LayerEffect &effect, const EffectTarget &source,
                                  const EffectTarget &dest, const ScissorRect &region, const ClipUniforms &clip);
}

#endif
