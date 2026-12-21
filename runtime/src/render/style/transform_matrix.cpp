#include "render/style/transform_matrix.h"

#include <cmath>

namespace creact {
    TransformMatrix2x3 multiply(const TransformMatrix2x3 &lhs, const TransformMatrix2x3 &rhs) {
        TransformMatrix2x3 m;
        m.a = lhs.a * rhs.a + lhs.c * rhs.b;
        m.b = lhs.b * rhs.a + lhs.d * rhs.b;
        m.c = lhs.a * rhs.c + lhs.c * rhs.d;
        m.d = lhs.b * rhs.c + lhs.d * rhs.d;
        m.tx = lhs.a * rhs.tx + lhs.c * rhs.ty + lhs.tx;
        m.ty = lhs.b * rhs.tx + lhs.d * rhs.ty + lhs.ty;
        m.txPerWidth = lhs.a * rhs.txPerWidth + lhs.c * rhs.tyPerWidth + lhs.txPerWidth;
        m.txPerHeight = lhs.a * rhs.txPerHeight + lhs.c * rhs.tyPerHeight + lhs.txPerHeight;
        m.tyPerWidth = lhs.b * rhs.txPerWidth + lhs.d * rhs.tyPerWidth + lhs.tyPerWidth;
        m.tyPerHeight = lhs.b * rhs.txPerHeight + lhs.d * rhs.tyPerHeight + lhs.tyPerHeight;

        return m;
    }

    TransformMatrix2x3 translationMatrix(const LengthPercentage &x, const LengthPercentage &y) {
        return {.tx = x.px, .ty = y.px, .txPerWidth = x.percent / 100.0f, .tyPerHeight = y.percent / 100.0f};
    }

    TransformMatrix2x3 scaleMatrix(float sx, float sy) {
        return {.a = sx, .d = sy};
    }

    TransformMatrix2x3 rotationMatrix(float radians) {
        const float cosine = std::cos(radians);
        const float sine = std::sin(radians);

        return {.a = cosine, .b = sine, .c = -sine, .d = cosine};
    }

    TransformMatrix2x3 skewMatrix(float skewX, float skewY) {
        return {.b = std::tan(skewY), .c = std::tan(skewX)};
    }
}
