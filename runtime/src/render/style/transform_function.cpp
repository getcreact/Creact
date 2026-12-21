#include "render/style/transform_function.h"

namespace creact {
    TransformMatrix2x3 TransformFunction::toMatrix() const {
        switch (op) {
            case TransformOp::Translate: return translationMatrix(x, y);
            case TransformOp::Scale: return scaleMatrix(sx, sy);
            case TransformOp::Rotate: return rotationMatrix(angle);
            case TransformOp::Skew: return skewMatrix(skewX, skewY);
            case TransformOp::Matrix: return matrix;
        }

        return {};
    }

    bool TransformFunction::operator==(const TransformFunction &o) const {
        if (op != o.op) return false;

        switch (op) {
            case TransformOp::Translate: return x == o.x && y == o.y;
            case TransformOp::Scale: return sx == o.sx && sy == o.sy;
            case TransformOp::Rotate: return angle == o.angle;
            case TransformOp::Skew: return skewX == o.skewX && skewY == o.skewY;
            case TransformOp::Matrix: return matrix == o.matrix;
        }

        return false;
    }

    TransformMatrix2x3 transformListMatrix(std::span<const TransformFunction> list) {
        TransformMatrix2x3 acc;
        for (const TransformFunction &f: list) acc = multiply(acc, f.toMatrix());

        return acc;
    }
}
