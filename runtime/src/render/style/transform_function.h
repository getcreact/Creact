#ifndef CREACT_RENDER_STYLE_TRANSFORM_FUNCTION_H
#define CREACT_RENDER_STYLE_TRANSFORM_FUNCTION_H

#include "render/style/length_percentage.h"
#include "render/style/transform_matrix.h"

#include <cstdint>
#include <span>
#include <vector>

namespace creact {
    enum class TransformOp : uint8_t {
        Translate,
        Scale,
        Rotate,
        Skew,
        Matrix,
    };

    struct TransformFunction {
        TransformOp op = TransformOp::Matrix;
        LengthPercentage x;
        LengthPercentage y;
        float sx = 1.0f, sy = 1.0f;
        float angle = 0.0f;
        float skewX = 0.0f, skewY = 0.0f;
        TransformMatrix2x3 matrix;

        TransformMatrix2x3 toMatrix() const;

        bool operator==(const TransformFunction &o) const;
    };

    using TransformList = std::vector<TransformFunction>;

    TransformMatrix2x3 transformListMatrix(std::span<const TransformFunction> list);
}

#endif
