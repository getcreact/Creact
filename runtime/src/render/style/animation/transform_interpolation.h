#ifndef CREACT_RENDER_STYLE_ANIMATION_TRANSFORM_INTERPOLATION_H
#define CREACT_RENDER_STYLE_ANIMATION_TRANSFORM_INTERPOLATION_H

#include "render/style/length_percentage.h"
#include "render/style/transform_function.h"
#include "render/style/transform_matrix.h"

#include <optional>

namespace creact {
    struct DecomposedTranslation {
        float x = 0.0f;
        float y = 0.0f;
        float xPerWidth = 0.0f;
        float xPerHeight = 0.0f;
        float yPerWidth = 0.0f;
        float yPerHeight = 0.0f;
    };

    struct DecomposedTransform {
        DecomposedTranslation translate;
        float scaleX = 1.0f;
        float scaleY = 1.0f;
        float angleDeg = 0.0f;
        float m11 = 1.0f, m12 = 0.0f, m21 = 0.0f, m22 = 1.0f;
    };

    LengthPercentage lerpLength(const LengthPercentage &a, const LengthPercentage &b, float t);

    std::optional<DecomposedTransform> decomposeTransform(const TransformMatrix2x3 &m);

    TransformMatrix2x3 recomposeTransform(const DecomposedTransform &d);

    TransformMatrix2x3 interpolateMatrices(const TransformMatrix2x3 &a, const TransformMatrix2x3 &b, float t);

    TransformList interpolateTransformLists(const TransformList &a, const TransformList &b, float t);
}

#endif
