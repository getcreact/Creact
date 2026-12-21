#include "render/backend/draw/effect_masks.h"

#include "diagnostics/log.h"
#include "render/node_transform.h"
#include "render/style/clip_path_geometry.h"

#include <algorithm>
#include <iterator>
#include <optional>

namespace creact {
    namespace {
        void placeRoundedMask(EffectMask &m, const Affine2D &inverse, float x, float y, float w, float h,
                              const float (&radii)[4]) {
            m.kind = MaskKind::RoundedRect;
            (Affine2D::translation(-(x + w * 0.5f), -(y + h * 0.5f)) * inverse).store(m.toLocal);
            m.half[0] = w * 0.5f;
            m.half[1] = h * 0.5f;
            std::copy(std::begin(radii), std::end(radii), std::begin(m.radii));
        }

        void placeEllipseMask(EffectMask &m, const Affine2D &inverse, float left, float top,
                              const ResolvedClipPath &c) {
            m.kind = MaskKind::Ellipse;
            (Affine2D::translation(-(left + c.cx), -(top + c.cy)) * inverse).store(m.toLocal);
            m.half[0] = c.rx;
            m.half[1] = c.ry;
        }

        void placePolygonMask(EffectMask &m, const Affine2D &inverse, float left, float top,
                              const ResolvedClipPath &c) {
            m.kind = c.evenOdd ? MaskKind::PolygonEvenOdd : MaskKind::PolygonNonZero;
            (Affine2D::translation(-left, -top) * inverse).store(m.toLocal);
            const size_t count = c.pointCount();
            const size_t kept = std::min(count, size_t(kMaxMaskPoints));
            if (count > kept) {
                diag::warnOnce("clip-path-points", "creact: clip-path polygon() with %zu points uses the first %d",
                               count, kMaxMaskPoints);
            }

            m.pointCount = int(kept);
            for (size_t i = 0; i < kept; ++i) {
                m.points[i][0] = c.pointX(i);
                m.points[i][1] = c.pointY(i);
            }
        }
    }

    EffectMask boxMask(const PrimitiveNode &n, const Affine2D &drawTransform, float left, float top) {
        EffectMask m;
        const std::optional<Affine2D> inverse = drawTransform.inverse();
        if (!inverse) return m;

        const RoundedRect r = borderBoxShape(n, left, top);
        placeRoundedMask(m, *inverse, r.x, r.y, r.w, r.h, r.radii);

        return m;
    }

    EffectMask clipPathMask(const PrimitiveNode &n, const Affine2D &drawTransform, float left, float top) {
        EffectMask m;
        const std::optional<Affine2D> inverse = drawTransform.inverse();
        if (!inverse) return m;

        const ResolvedClipPath c = resolveClipPath(n.paint.filters().clipPath, n.layout.w, n.layout.h);
        switch (c.kind) {
            case ClipPathKind::None: break;
            case ClipPathKind::Inset: placeRoundedMask(m, *inverse, left + c.x, top + c.y, c.w, c.h, c.radii); break;
            case ClipPathKind::Circle:
            case ClipPathKind::Ellipse: placeEllipseMask(m, *inverse, left, top, c); break;
            case ClipPathKind::Polygon: placePolygonMask(m, *inverse, left, top, c); break;
        }

        return m;
    }
}
