#include "layout/yoga/box_sizing.h"

#include "render/primitive_node.h"

#include <yoga/Yoga.h>

#include <algorithm>
#include <cmath>

namespace creact {
    namespace {
        constexpr YGEdge kBoxEdges[] = {YGEdgeLeft, YGEdgeTop,        YGEdgeRight,    YGEdgeBottom, YGEdgeStart,
                                        YGEdgeEnd,  YGEdgeHorizontal, YGEdgeVertical, YGEdgeAll};

        bool hasPadding(YGNodeConstRef y, YGEdge edge) {
            const YGValue v = YGNodeStyleGetPadding(y, edge);

            return v.unit == YGUnitPercent || (v.unit == YGUnitPoint && v.value != 0.0f);
        }

        bool hasBorder(YGNodeConstRef y, YGEdge edge) {
            const float w = YGNodeStyleGetBorder(y, edge);

            return !std::isnan(w) && w != 0.0f;
        }

        bool hasPaddingOrBorder(YGNodeConstRef y) {
            return std::ranges::any_of(kBoxEdges, [y](YGEdge e) { return hasPadding(y, e) || hasBorder(y, e); });
        }
    }

    void syncBoxSizing(PrimitiveNode *node) {
        if (!node || !node->yoga) return;

        node->layoutSpec.hasPaddingOrBorder = hasPaddingOrBorder(node->yoga);
        const bool contentBox = !node->layoutSpec.borderBoxSizing && node->layoutSpec.hasPaddingOrBorder;
        const YGBoxSizing sizing = contentBox ? YGBoxSizingContentBox : YGBoxSizingBorderBox;
        if (YGNodeStyleGetBoxSizing(node->yoga) != sizing) YGNodeStyleSetBoxSizing(node->yoga, sizing);
    }
}
