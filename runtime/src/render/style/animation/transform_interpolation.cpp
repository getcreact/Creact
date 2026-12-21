#include "render/style/animation/transform_interpolation.h"

#include "core/math.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <optional>

namespace creact {
    namespace {
        constexpr float kRadToDeg = 57.29577951308232f;
        constexpr float kDegToRad = 0.017453292519943295f;

        struct Basis {
            double m11, m12, m21, m22;
        };

        struct AxisScale {
            double x, y;
        };

        TransformFunction interpolateFunction(const TransformFunction &a, const TransformFunction &b, float t) {
            TransformFunction r{.op = a.op};
            switch (a.op) {
                case TransformOp::Translate:
                    r.x = lerpLength(a.x, b.x, t);
                    r.y = lerpLength(a.y, b.y, t);
                    break;
                case TransformOp::Scale:
                    r.sx = lerp(a.sx, b.sx, t);
                    r.sy = lerp(a.sy, b.sy, t);
                    break;
                case TransformOp::Rotate: r.angle = lerp(a.angle, b.angle, t); break;
                case TransformOp::Skew:
                    r.skewX = lerp(a.skewX, b.skewX, t);
                    r.skewY = lerp(a.skewY, b.skewY, t);
                    break;
                case TransformOp::Matrix: r.matrix = interpolateMatrices(a.matrix, b.matrix, t); break;
            }

            return r;
        }

        double determinantOf(const Basis &b) {
            return b.m11 * b.m22 - b.m12 * b.m21;
        }

        AxisScale axisScaleOf(const Basis &b) {
            AxisScale s{std::sqrt(b.m11 * b.m11 + b.m12 * b.m12), std::sqrt(b.m21 * b.m21 + b.m22 * b.m22)};
            if (determinantOf(b) < 0.0) {
                if (b.m11 < b.m22) s.x = -s.x;
                else s.y = -s.y;
            }

            return s;
        }

        Basis withoutScale(Basis b, const AxisScale &s) {
            if (s.x != 0.0) {
                b.m11 /= s.x;
                b.m12 /= s.x;
            }

            if (s.y != 0.0) {
                b.m21 /= s.y;
                b.m22 /= s.y;
            }

            return b;
        }

        Basis rotated(const Basis &b, double cs, double sn) {
            return {
                cs * b.m11 + sn * b.m21, cs * b.m12 + sn * b.m22, -sn * b.m11 + cs * b.m21, -sn * b.m12 + cs * b.m22
            };
        }

        DecomposedTranslation translationOf(const TransformMatrix2x3 &m) {
            return {m.tx, m.ty, m.txPerWidth, m.txPerHeight, m.tyPerWidth, m.tyPerHeight};
        }

        DecomposedTranslation lerpTranslation(const DecomposedTranslation &a, const DecomposedTranslation &b, float t) {
            return {
                lerp(a.x, b.x, t),
                lerp(a.y, b.y, t),
                lerp(a.xPerWidth, b.xPerWidth, t),
                lerp(a.xPerHeight, b.xPerHeight, t),
                lerp(a.yPerWidth, b.yPerWidth, t),
                lerp(a.yPerHeight, b.yPerHeight, t)
            };
        }

        void unflipOppositeAxes(DecomposedTransform &a, const DecomposedTransform &b) {
            if ((a.scaleX < 0 && b.scaleY < 0) || (a.scaleY < 0 && b.scaleX < 0)) {
                a.scaleX = -a.scaleX;
                a.scaleY = -a.scaleY;
                a.angleDeg += a.angleDeg < 0 ? 180.0f : -180.0f;
            }
        }

        void takeShorterRotation(DecomposedTransform &a, DecomposedTransform &b) {
            if (a.angleDeg == 0.0f) a.angleDeg = 360.0f;

            if (b.angleDeg == 0.0f) b.angleDeg = 360.0f;

            if (std::fabs(a.angleDeg - b.angleDeg) > 180.0f) {
                if (a.angleDeg > b.angleDeg) a.angleDeg -= 360.0f;
                else b.angleDeg -= 360.0f;
            }
        }

        DecomposedTransform lerpDecomposed(const DecomposedTransform &a, const DecomposedTransform &b, float t) {
            DecomposedTransform r;
            r.translate = lerpTranslation(a.translate, b.translate, t);
            r.scaleX = lerp(a.scaleX, b.scaleX, t);
            r.scaleY = lerp(a.scaleY, b.scaleY, t);
            r.angleDeg = lerp(a.angleDeg, b.angleDeg, t);
            r.m11 = lerp(a.m11, b.m11, t);
            r.m12 = lerp(a.m12, b.m12, t);
            r.m21 = lerp(a.m21, b.m21, t);
            r.m22 = lerp(a.m22, b.m22, t);

            return r;
        }

        TransformMatrix2x3 suffixMatrix(const TransformList &list, size_t from) {
            TransformMatrix2x3 m;
            for (size_t i = from; i < list.size(); ++i) m = multiply(m, list[i].toMatrix());

            return m;
        }

        TransformFunction identityLike(const TransformFunction &f) {
            return TransformFunction{.op = f.op};
        }

        TransformFunction interpolatedTail(const TransformList &a, const TransformList &b, size_t from, float t) {
            const TransformMatrix2x3 matrix = interpolateMatrices(suffixMatrix(a, from), suffixMatrix(b, from), t);

            return {.op = TransformOp::Matrix, .matrix = matrix};
        }
    }

    LengthPercentage lerpLength(const LengthPercentage &a, const LengthPercentage &b, float t) {
        return LengthPercentage{lerp(a.percent, b.percent, t), lerp(a.px, b.px, t)};
    }

    std::optional<DecomposedTransform> decomposeTransform(const TransformMatrix2x3 &m) {
        Basis basis{m.a, m.b, m.c, m.d};
        if (determinantOf(basis) == 0.0) return std::nullopt;

        const AxisScale scale = axisScaleOf(basis);
        basis = withoutScale(basis, scale);
        const double angle = std::atan2(basis.m12, basis.m11);
        if (angle != 0.0) basis = rotated(basis, basis.m11, -basis.m12);

        DecomposedTransform d;
        d.translate = translationOf(m);
        d.scaleX = float(scale.x);
        d.scaleY = float(scale.y);
        d.angleDeg = float(angle) * kRadToDeg;
        d.m11 = float(basis.m11);
        d.m12 = float(basis.m12);
        d.m21 = float(basis.m21);
        d.m22 = float(basis.m22);

        return d;
    }

    TransformMatrix2x3 recomposeTransform(const DecomposedTransform &d) {
        const double angle = d.angleDeg * kDegToRad;
        const Basis r = rotated({d.m11, d.m12, d.m21, d.m22}, std::cos(angle), std::sin(angle));
        const DecomposedTranslation &translate = d.translate;

        return {
            .a = float(r.m11 * d.scaleX),
            .b = float(r.m12 * d.scaleX),
            .c = float(r.m21 * d.scaleY),
            .d = float(r.m22 * d.scaleY),
            .tx = translate.x,
            .ty = translate.y,
            .txPerWidth = translate.xPerWidth,
            .txPerHeight = translate.xPerHeight,
            .tyPerWidth = translate.yPerWidth,
            .tyPerHeight = translate.yPerHeight
        };
    }

    TransformMatrix2x3 interpolateMatrices(const TransformMatrix2x3 &a, const TransformMatrix2x3 &b, float t) {
        std::optional<DecomposedTransform> da = decomposeTransform(a);
        std::optional<DecomposedTransform> db = decomposeTransform(b);
        if (!da || !db) return t < 0.5f ? a : b;

        unflipOppositeAxes(*da, *db);
        takeShorterRotation(*da, *db);

        return recomposeTransform(lerpDecomposed(*da, *db, t));
    }

    TransformList interpolateTransformLists(const TransformList &a, const TransformList &b, float t) {
        const size_t n = std::max(a.size(), b.size());
        TransformList result;
        result.reserve(n);
        for (size_t i = 0; i < n; ++i) {
            const TransformFunction fa = i < a.size() ? a[i] : identityLike(b[i]);
            const TransformFunction fb = i < b.size() ? b[i] : identityLike(a[i]);
            if (fa.op != fb.op) {
                result.push_back(interpolatedTail(a, b, i, t));

                break;
            }

            result.push_back(interpolateFunction(fa, fb, t));
        }

        return result;
    }
}
