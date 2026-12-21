#include "layout/yoga/block_flow.h"

#include "layout/yoga/display_mode.h"
#include "layout/yoga/flow.h"
#include "layout/yoga/mixed_lengths.h"
#include "layout/yoga/yoga_insets.h"

#include <yoga/Yoga.h>

#include <algorithm>
#include <iterator>

namespace creact {
    namespace {
        constexpr YGEdge kMarginEdges[] = {YGEdgeLeft,       YGEdgeTop,      YGEdgeRight, YGEdgeBottom,
                                           YGEdgeHorizontal, YGEdgeVertical, YGEdgeAll};

        uint8_t edgeBit(YGEdge edge) {
            const auto *at = std::ranges::find(kMarginEdges, edge);

            return uint8_t(1u << unsigned(at - std::begin(kMarginEdges)));
        }

        bool isAutoEdge(const PrimitiveNode *node, YGEdge edge) {
            return (node->layoutSpec.autoMarginEdges & edgeBit(edge)) != 0;
        }

        void markAutoEdge(PrimitiveNode *node, YGEdge edge, bool isAuto) {
            uint8_t &edges = node->layoutSpec.autoMarginEdges;
            edges = isAuto ? uint8_t(edges | edgeBit(edge)) : uint8_t(edges & ~edgeBit(edge));
        }

        bool keepsYogaAutoMargins(const PrimitiveNode *node) {
            const PrimitiveNode *parent = formattingParent(node);

            return !parent || !parent->yoga || !formsBlockFlow(parent) || isOutOfFlow(node->layoutSpec.position);
        }

        void writeAutoEdge(PrimitiveNode *node, YGEdge edge) {
            if (keepsYogaAutoMargins(node)) YGNodeStyleSetMarginAuto(node->yoga, edge);
            else YGNodeStyleSetMargin(node->yoga, edge, 0.0f);
        }

        bool isDeclared(YGNodeConstRef y, YGEdge edge) {
            return YGNodeStyleGetMargin(y, edge).unit != YGUnitUndefined;
        }

        YGEdge declaringEdge(YGNodeConstRef y, YGEdge side) {
            if (isDeclared(y, side)) return side;

            return isDeclared(y, YGEdgeHorizontal) ? YGEdgeHorizontal : YGEdgeAll;
        }

        bool sideIsAuto(const PrimitiveNode *node, YGEdge side) {
            return isAutoEdge(node, declaringEdge(node->yoga, side));
        }

        float freeInlineSpace(const PrimitiveNode *node) {
            YGNodeRef y = node->yoga;
            YGNodeRef parent = YGNodeGetParent(y);
            const float inner = YGNodeLayoutGetWidth(parent) - horizontalPaddingBorder(parent);
            const float used = YGNodeLayoutGetMargin(y, YGEdgeLeft) + YGNodeLayoutGetWidth(y) +
                               YGNodeLayoutGetMargin(y, YGEdgeRight);

            return std::max(0.0f, inner - used);
        }

        bool hasAutoBlockInsets(YGNodeConstRef y) {
            for (const YGEdge edge: {YGEdgeTop, YGEdgeBottom, YGEdgeVertical, YGEdgeAll}) {
                if (YGNodeStyleGetPosition(y, edge).unit != YGUnitUndefined) return false;
            }

            return true;
        }

        bool isInFlowBox(YGNodeConstRef y) {
            return YGNodeStyleGetPositionType(y) != YGPositionTypeAbsolute && YGNodeStyleGetDisplay(y) == YGDisplayFlex;
        }

        YGNodeRef previousInFlowSibling(YGNodeRef parent, YGNodeRef y) {
            YGNodeRef previous = nullptr;
            const size_t count = YGNodeGetChildCount(parent);
            for (size_t i = 0; i < count; ++i) {
                YGNodeRef child = YGNodeGetChild(parent, i);
                if (child == y) return previous;

                if (isInFlowBox(child)) previous = child;
            }

            return nullptr;
        }

        float marginBoxBottom(YGNodeConstRef y) {
            return YGNodeLayoutGetTop(y) + YGNodeLayoutGetHeight(y) + YGNodeLayoutGetMargin(y, YGEdgeBottom);
        }

        bool laysOutInBlockFlow(const PrimitiveNode *node) {
            const PrimitiveNode *parent = node->parent;

            return parent && parent->yoga && YGNodeGetParent(node->yoga) == parent->yoga && formsBlockFlow(parent);
        }
    }

    void writeMargin(PrimitiveNode *node, YGEdge edge, const Length &length) {
        const bool isAuto = length.unit == LengthUnit::Auto;
        markAutoEdge(node, edge, isAuto);
        if (assignMixedLength(node, MixedLengthProp::Margin, edge, length)) return;

        if (isAuto) writeAutoEdge(node, edge);
        else setMargin(node->yoga, edge, length);
    }

    void resolveAutoMargins(PrimitiveNode *node) {
        if (node->layoutSpec.autoMarginEdges == 0) return;

        for (const YGEdge edge: kMarginEdges) {
            if (isAutoEdge(node, edge)) writeAutoEdge(node, edge);
        }
    }

    float autoMarginShift(const PrimitiveNode *node) {
        if (node->layoutSpec.autoMarginEdges == 0 || keepsYogaAutoMargins(node) || !laysOutInBlockFlow(node)) {
            return 0.0f;
        }

        const bool left = sideIsAuto(node, YGEdgeLeft);
        const bool right = sideIsAuto(node, YGEdgeRight);
        if (!left) return 0.0f;

        const float free = freeInlineSpace(node);

        return right ? free / 2.0f : free;
    }

    float staticPositionShift(const PrimitiveNode *node) {
        if (node->layoutSpec.position != PositionMode::Absolute || !laysOutInBlockFlow(node)) return 0.0f;

        YGNodeRef y = node->yoga;
        if (!hasAutoBlockInsets(y)) return 0.0f;

        const YGNodeRef previous = previousInFlowSibling(YGNodeGetParent(y), y);
        if (!previous) return 0.0f;

        const float staticTop = marginBoxBottom(previous) + YGNodeLayoutGetMargin(y, YGEdgeTop);

        return staticTop - YGNodeLayoutGetTop(y);
    }
}
