#include "render/style/clip_path_geometry.h"

#include "render/corner_radii.h"

#include <algorithm>
#include <cmath>

namespace creact {
    namespace {
        float sideRadius(ShapeRadius r, float c, float extent) {
            switch (r.kind) {
                case ShapeRadiusKind::ClosestSide: return std::max(0.0f, std::min(c, extent - c));
                case ShapeRadiusKind::FarthestSide: return std::max(0.0f, std::max(c, extent - c));
                case ShapeRadiusKind::Length: break;
            }

            return std::max(0.0f, r.value.resolve(extent));
        }

        float circleRadius(ShapeRadius r, float cx, float cy, float w, float h) {
            if (r.kind == ShapeRadiusKind::Length) {
                return std::max(0.0f, r.value.resolve(std::sqrt(w * w + h * h) / std::sqrt(2.0f)));
            }

            const float sx = sideRadius(r, cx, w);
            const float sy = sideRadius(r, cy, h);

            return r.kind == ShapeRadiusKind::ClosestSide ? std::min(sx, sy) : std::max(sx, sy);
        }

        void resolveInset(const ClipPathSpec &spec, float w, float h, ResolvedClipPath *r) {
            const float top = spec.inset[0].resolve(h);
            const float right = spec.inset[1].resolve(w);
            const float bottom = spec.inset[2].resolve(h);
            const float left = spec.inset[3].resolve(w);
            r->x = left;
            r->y = top;
            r->w = std::max(0.0f, w - left - right);
            r->h = std::max(0.0f, h - top - bottom);
            const float shortest = std::min(r->w, r->h);
            for (int i = 0; i < 4; ++i) r->radii[i] = spec.round[i].resolve(shortest);
            scaleCornerRadii(r->radii, r->w, r->h);
        }

        void resolveCenter(const ClipPathSpec &spec, float w, float h, ResolvedClipPath *r) {
            r->cx = spec.cx.resolve(w);
            r->cy = spec.cy.resolve(h);
        }

        bool insetContains(const ResolvedClipPath &c, float x, float y) {
            if (x < c.x || y < c.y || x > c.x + c.w || y > c.y + c.h) return false;

            return cornerRadiiContain(c.radii, c.w, c.h, x - c.x, y - c.y);
        }

        bool ellipseContains(const ResolvedClipPath &c, float x, float y) {
            if (c.rx <= 0.0f || c.ry <= 0.0f) return false;

            const float nx = (x - c.cx) / c.rx;
            const float ny = (y - c.cy) / c.ry;

            return nx * nx + ny * ny <= 1.0f;
        }

        bool polygonContains(const ResolvedClipPath &c, float x, float y) {
            const size_t n = c.pointCount();
            int winding = 0;
            bool odd = false;
            for (size_t i = 0, j = n - 1; i < n; j = i++) {
                const float xi = c.pointX(i), yi = c.pointY(i);
                const float xj = c.pointX(j), yj = c.pointY(j);
                if ((yi > y) == (yj > y) || x >= xj + (y - yj) * (xi - xj) / (yi - yj)) continue;

                odd = !odd;
                winding += yi > yj ? 1 : -1;
            }

            return c.evenOdd ? odd : winding != 0;
        }
    }

    ResolvedClipPath resolveClipPath(const ClipPathSpec &spec, float w, float h) {
        ResolvedClipPath r;
        r.kind = spec.kind;
        switch (spec.kind) {
            case ClipPathKind::None: break;
            case ClipPathKind::Inset: resolveInset(spec, w, h, &r); break;
            case ClipPathKind::Circle:
                resolveCenter(spec, w, h, &r);
                r.rx = r.ry = circleRadius(spec.rx, r.cx, r.cy, w, h);
                break;
            case ClipPathKind::Ellipse:
                resolveCenter(spec, w, h, &r);
                r.rx = sideRadius(spec.rx, r.cx, w);
                r.ry = sideRadius(spec.ry, r.cy, h);
                break;
            case ClipPathKind::Polygon:
                r.evenOdd = spec.evenOdd;
                r.polygon = spec.points;
                r.boxW = w;
                r.boxH = h;
                break;
        }

        return r;
    }

    bool clipPathContains(const ResolvedClipPath &c, float x, float y) {
        switch (c.kind) {
            case ClipPathKind::None: return true;
            case ClipPathKind::Inset: return insetContains(c, x, y);
            case ClipPathKind::Circle:
            case ClipPathKind::Ellipse: return ellipseContains(c, x, y);
            case ClipPathKind::Polygon: return polygonContains(c, x, y);
        }

        return true;
    }
}
