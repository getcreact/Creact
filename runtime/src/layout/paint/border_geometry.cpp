#include "layout/paint/border_geometry.h"

#include "diagnostics/log.h"
#include "layout/yoga/box_sizing.h"
#include "render/node_transform.h"

#include <yoga/Yoga.h>

#include <algorithm>

namespace creact {
    namespace {
        YGEdge yogaEdge(BorderSide side) {
            switch (side) {
                case BorderSide::Top: return YGEdgeTop;
                case BorderSide::Right: return YGEdgeRight;
                case BorderSide::Bottom: return YGEdgeBottom;
                case BorderSide::Left: return YGEdgeLeft;
            }

            return YGEdgeAll;
        }

        float sideWidth(const PrimitiveNode::Paint &p, BorderSide side) {
            return p.*kBorderSideWidth[sideIndex(side)];
        }

        void setSideWidth(PrimitiveNode::Paint &p, BorderSide side, float width) {
            p.*kBorderSideWidth[sideIndex(side)] = width;
        }

        float resolveCorner(const CornerRadius &r, float basis) {
            return r.percent ? r.value / 100.0f * basis : r.value;
        }

        bool anyPercent(const CornerRadius (&spec)[4]) {
            return std::any_of(std::begin(spec), std::end(spec), [](const CornerRadius &r) { return r.percent; });
        }

        void warnPercentOnOblong() {
            diag::warnOnce("border-radius-percent", "creact: a percent border-radius on a box that is not square "
                                                    "draws circular corners sized from the shorter side");
        }

        float yogaWidth(float w) {
            return w < 0.0f ? YGUndefined : w;
        }

        bool anyHiddenStyle(const PrimitiveNode::Paint &p) {
            return std::any_of(std::begin(p.fx.borderStyle), std::end(p.fx.borderStyle), borderStyleHidesWidth);
        }

        void syncYogaBorders(PrimitiveNode *node) {
            if (!node->yoga) return;

            const PrimitiveNode::Paint &p = node->paint;
            YGNodeStyleSetBorder(node->yoga, YGEdgeAll, p.borderWidth > 0.0f ? p.borderWidth : YGUndefined);
            const bool hidden = anyHiddenStyle(p);
            for (BorderSide side: {BorderSide::Top, BorderSide::Right, BorderSide::Bottom, BorderSide::Left}) {
                const float width = hidden ? usedBorderWidth(p, sideIndex(side)) : yogaWidth(sideWidth(p, side));
                YGNodeStyleSetBorder(node->yoga, yogaEdge(side), width);
            }

            syncBoxSizing(node);
        }
    }

    float computedBorderWidth(const PrimitiveNode::Paint &p, BorderSide side) {
        return usedBorderWidth(p, sideIndex(side));
    }

    void writeBorderWidth(PrimitiveNode *node, float width) {
        node->paint.borderWidth = width;
        syncYogaBorders(node);
    }

    void writeBorderSideWidth(PrimitiveNode *node, BorderSide side, float width) {
        setSideWidth(node->paint, side, width < 0.0f ? kUnsetSideWidth : width);
        syncYogaBorders(node);
    }

    void writeBorderStyle(PrimitiveNode *node, BorderSide side, BorderStyle style) {
        node->paint.fx.borderStyle[sideIndex(side)] = style;
        syncYogaBorders(node);
    }

    void writeCornerRadii(PrimitiveNode *node, const CornerRadius (&radii)[4]) {
        std::copy(std::begin(radii), std::end(radii), std::begin(node->paint.borderRadiusSpec));
        resolveBorderRadius(node);
    }

    void writeCornerRadius(PrimitiveNode *node, Corner corner, CornerRadius radius) {
        node->paint.borderRadiusSpec[cornerIndex(corner)] = radius;
        resolveBorderRadius(node);
    }

    void resolveBorderRadius(PrimitiveNode *node) {
        auto &p = node->paint;
        const float basis = std::min(node->layout.w, node->layout.h);
        const CornerRadius(&spec)[4] = p.borderRadiusSpec;
        if (anyPercent(spec) && node->layout.w != node->layout.h) warnPercentOnOblong();

        p.borderRadiusTL = resolveCorner(spec[0], basis);
        p.borderRadiusTR = resolveCorner(spec[1], basis);
        p.borderRadiusBR = resolveCorner(spec[2], basis);
        p.borderRadiusBL = resolveCorner(spec[3], basis);
        const bool uniform = p.borderRadiusTL == p.borderRadiusTR && p.borderRadiusTL == p.borderRadiusBR &&
                             p.borderRadiusTL == p.borderRadiusBL;
        p.borderRadius = uniform ? p.borderRadiusTL : 0.0f;
    }
}
