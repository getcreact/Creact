#ifndef CREACT_RENDER_AFFINE_H
#define CREACT_RENDER_AFFINE_H

#include <algorithm>
#include <cmath>
#include <optional>

namespace creact {
    struct Point2D {
        float x = 0.0f;
        float y = 0.0f;
    };

    struct Affine2D {
        float a = 1.0f;
        float b = 0.0f;
        float c = 0.0f;
        float d = 1.0f;
        float tx = 0.0f;
        float ty = 0.0f;

        static Affine2D identity() { return Affine2D{}; }

        static Affine2D translation(float x, float y) { return Affine2D{1.0f, 0.0f, 0.0f, 1.0f, x, y}; }

        bool isIdentity() const { return isTranslation() && tx == 0.0f && ty == 0.0f; }

        bool isTranslation() const { return a == 1.0f && b == 0.0f && c == 0.0f && d == 1.0f; }

        bool isAxisAligned() const { return b == 0.0f && c == 0.0f; }

        float determinant() const { return a * d - b * c; }

        bool invertible() const {
            const float det = determinant();

            return std::isfinite(det) && std::fabs(det) > 1e-12f;
        }

        Point2D apply(float x, float y) const { return Point2D{a * x + c * y + tx, b * x + d * y + ty}; }

        float scaleX() const { return std::sqrt(a * a + b * b); }

        float scaleY() const { return std::sqrt(c * c + d * d); }

        std::optional<Affine2D> inverse() const {
            if (!invertible()) return std::nullopt;

            const float inv = 1.0f / determinant();
            Affine2D r{d * inv, -b * inv, -c * inv, a * inv, 0.0f, 0.0f};
            r.tx = -(r.a * tx + r.c * ty);
            r.ty = -(r.b * tx + r.d * ty);

            return r;
        }

        void store(float (&out)[6]) const {
            out[0] = a;
            out[1] = b;
            out[2] = c;
            out[3] = d;
            out[4] = tx;
            out[5] = ty;
        }

        bool operator==(const Affine2D &o) const = default;
    };

    inline Affine2D operator*(const Affine2D &l, const Affine2D &r) {
        return Affine2D{l.a * r.a + l.c * r.b, l.b * r.a + l.d * r.b,          l.a * r.c + l.c * r.d,
                        l.b * r.c + l.d * r.d, l.a * r.tx + l.c * r.ty + l.tx, l.b * r.tx + l.d * r.ty + l.ty};
    }

    struct AffineBounds {
        float x0 = 0.0f, y0 = 0.0f, x1 = 0.0f, y1 = 0.0f;

        bool empty() const { return !(x1 > x0 && y1 > y0); }
    };

    inline AffineBounds unite(const AffineBounds &l, const AffineBounds &r) {
        return AffineBounds{std::min(l.x0, r.x0), std::min(l.y0, r.y0), std::max(l.x1, r.x1), std::max(l.y1, r.y1)};
    }

    inline AffineBounds intersect(const AffineBounds &l, const AffineBounds &r) {
        return AffineBounds{std::max(l.x0, r.x0), std::max(l.y0, r.y0), std::min(l.x1, r.x1), std::min(l.y1, r.y1)};
    }

    inline AffineBounds pointBounds(Point2D p) {
        return AffineBounds{p.x, p.y, p.x, p.y};
    }

    inline AffineBounds transformedBounds(const Affine2D &m, float x, float y, float w, float h) {
        if (m.isTranslation()) return AffineBounds{x + m.tx, y + m.ty, x + w + m.tx, y + h + m.ty};

        AffineBounds b = pointBounds(m.apply(x, y));
        b = unite(b, pointBounds(m.apply(x + w, y)));
        b = unite(b, pointBounds(m.apply(x + w, y + h)));

        return unite(b, pointBounds(m.apply(x, y + h)));
    }
}

#endif
