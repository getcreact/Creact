#ifndef CREACT_RENDER_STYLE_TRANSFORM_MATRIX_H
#define CREACT_RENDER_STYLE_TRANSFORM_MATRIX_H

#include "render/style/length_percentage.h"

namespace creact {
    struct TransformMatrix2x3 {
        float a = 1.0f;
        float b = 0.0f;
        float c = 0.0f;
        float d = 1.0f;
        float tx = 0.0f;
        float ty = 0.0f;
        float txPerWidth = 0.0f;
        float txPerHeight = 0.0f;
        float tyPerWidth = 0.0f;
        float tyPerHeight = 0.0f;

        static TransformMatrix2x3 identity() { return TransformMatrix2x3{}; }

        bool isSizeIndependent() const {
            return txPerWidth == 0.0f && txPerHeight == 0.0f && tyPerWidth == 0.0f && tyPerHeight == 0.0f;
        }

        bool isIdentity() const {
            return a == 1.0f && b == 0.0f && c == 0.0f && d == 1.0f && tx == 0.0f && ty == 0.0f && isSizeIndependent();
        }

        TransformMatrix2x3 resolved(float width, float height) const {
            TransformMatrix2x3 m;
            m.a = a;
            m.b = b;
            m.c = c;
            m.d = d;
            m.tx = tx + txPerWidth * width + txPerHeight * height;
            m.ty = ty + tyPerWidth * width + tyPerHeight * height;

            return m;
        }

        bool operator==(const TransformMatrix2x3 &) const = default;
    };

    TransformMatrix2x3 multiply(const TransformMatrix2x3 &lhs, const TransformMatrix2x3 &rhs);

    TransformMatrix2x3 translationMatrix(const LengthPercentage &x, const LengthPercentage &y);

    TransformMatrix2x3 scaleMatrix(float sx, float sy);

    TransformMatrix2x3 rotationMatrix(float radians);

    TransformMatrix2x3 skewMatrix(float skewX, float skewY);
}

#endif
