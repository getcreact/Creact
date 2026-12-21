#ifndef CREACT_RENDER_NODE_TRANSFORM_H
#define CREACT_RENDER_NODE_TRANSFORM_H

#include "render/affine.h"
#include "render/corner_radii.h"
#include "render/primitive_node.h"

#include <algorithm>
#include <cstddef>

namespace creact {
    inline Affine2D ownTransform(const PrimitiveNode &n, float left, float top) {
        const TransformMatrix2x3 &spec = n.paint.transform;
        if (spec.isIdentity()) return Affine2D::identity();

        const TransformMatrix2x3 m = spec.resolved(n.layout.w, n.layout.h);
        const float cx = left + n.layout.w * 0.5f;
        const float cy = top + n.layout.h * 0.5f;

        return Affine2D{m.a, m.b, m.c, m.d, cx + m.tx - (m.a * cx + m.c * cy), cy + m.ty - (m.b * cx + m.d * cy)};
    }

    inline Affine2D ownLayoutTransform(const PrimitiveNode &n) {
        return ownTransform(n, n.layout.x, n.layout.y);
    }

    inline bool clipsChildren(const PrimitiveNode &n) {
        return n.overflow != OverflowMode::Visible;
    }

    struct BorderInsets {
        float top = 0.0f, right = 0.0f, bottom = 0.0f, left = 0.0f;
    };

    inline constexpr float PrimitiveNode::Paint::*kBorderSideWidth[4] = {
        &PrimitiveNode::Paint::borderTopW,
        &PrimitiveNode::Paint::borderRightW,
        &PrimitiveNode::Paint::borderBottomW,
        &PrimitiveNode::Paint::borderLeftW,
    };

    inline float usedBorderWidth(const PrimitiveNode::Paint &p, size_t side) {
        if (borderStyleHidesWidth(p.fx.borderStyle[side])) return 0.0f;

        const float declared = p.*kBorderSideWidth[side];

        return std::max(0.0f, declared >= 0.0f ? declared : p.borderWidth);
    }

    inline BorderInsets borderInsets(const PrimitiveNode::Paint &p) {
        return BorderInsets{usedBorderWidth(p, 0), usedBorderWidth(p, 1), usedBorderWidth(p, 2), usedBorderWidth(p, 3)};
    }

    struct RoundedRect {
        float x = 0.0f, y = 0.0f, w = 0.0f, h = 0.0f;
        float radii[4] = {0.0f, 0.0f, 0.0f, 0.0f};

        bool rounded() const { return radii[0] > 0.0f || radii[1] > 0.0f || radii[2] > 0.0f || radii[3] > 0.0f; }
    };

    inline void limitRadii(RoundedRect &r) {
        scaleCornerRadii(r.radii, r.w, r.h);
    }

    inline RoundedRect borderBoxShape(const PrimitiveNode &n, float left, float top) {
        const PrimitiveNode::Paint &p = n.paint;
        RoundedRect r{
            left, top, n.layout.w, n.layout.h, {p.borderRadiusTL, p.borderRadiusTR, p.borderRadiusBR, p.borderRadiusBL}
        };
        limitRadii(r);

        return r;
    }

    inline RoundedRect paddingBoxShape(const PrimitiveNode &n, float left, float top) {
        const RoundedRect outer = borderBoxShape(n, left, top);
        const BorderInsets b = borderInsets(n.paint);
        RoundedRect r;
        r.x = left + b.left;
        r.y = top + b.top;
        r.w = std::max(0.0f, n.layout.w - b.left - b.right);
        r.h = std::max(0.0f, n.layout.h - b.top - b.bottom);
        r.radii[0] = outer.radii[0] - std::max(b.top, b.left);
        r.radii[1] = outer.radii[1] - std::max(b.top, b.right);
        r.radii[2] = outer.radii[2] - std::max(b.bottom, b.right);
        r.radii[3] = outer.radii[3] - std::max(b.bottom, b.left);
        limitRadii(r);

        return r;
    }

    inline constexpr float kUnclippedExtent = 1.0e6f;

    inline void unclipAxis(float &origin, float &extent) {
        origin -= kUnclippedExtent;
        extent += 2.0f * kUnclippedExtent;
    }

    inline void squareCorners(RoundedRect &r) {
        for (float &radius: r.radii) radius = 0.0f;
    }

    inline RoundedRect overflowClipShape(const PrimitiveNode &n, float left, float top) {
        RoundedRect r = paddingBoxShape(n, left, top);
        if (n.overflow != OverflowMode::Clip) return r;

        const bool clipX = n.overflowX != OverflowMode::Visible;
        const bool clipY = n.overflowY != OverflowMode::Visible;
        if (clipX && clipY) return r;

        if (!clipX) unclipAxis(r.x, r.w);
        if (!clipY) unclipAxis(r.y, r.h);
        squareCorners(r);

        return r;
    }

    inline bool roundedRectBoundsContain(const RoundedRect &r, float px, float py) {
        return px >= r.x && py >= r.y && px < r.x + r.w && py < r.y + r.h;
    }

    inline bool roundedRectContains(const RoundedRect &r, float px, float py) {
        if (!roundedRectBoundsContain(r, px, py)) return false;

        return !r.rounded() || cornerRadiiContain(r.radii, r.w, r.h, px - r.x, py - r.y);
    }
}

#endif
