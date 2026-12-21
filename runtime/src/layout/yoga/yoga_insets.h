#ifndef CREACT_LAYOUT_YOGA_YOGA_INSETS_H
#define CREACT_LAYOUT_YOGA_YOGA_INSETS_H

#include <yoga/Yoga.h>

namespace creact {
    inline float paddingBorderAt(YGNodeConstRef y, YGEdge edge) {
        return YGNodeLayoutGetPadding(y, edge) + YGNodeLayoutGetBorder(y, edge);
    }

    inline float horizontalBorder(YGNodeConstRef y) {
        return YGNodeLayoutGetBorder(y, YGEdgeLeft) + YGNodeLayoutGetBorder(y, YGEdgeRight);
    }

    inline float verticalBorder(YGNodeConstRef y) {
        return YGNodeLayoutGetBorder(y, YGEdgeTop) + YGNodeLayoutGetBorder(y, YGEdgeBottom);
    }

    inline float horizontalPaddingBorder(YGNodeConstRef y) {
        return YGNodeLayoutGetPadding(y, YGEdgeLeft) + YGNodeLayoutGetPadding(y, YGEdgeRight) + horizontalBorder(y);
    }

    inline float verticalPaddingBorder(YGNodeConstRef y) {
        return YGNodeLayoutGetPadding(y, YGEdgeTop) + YGNodeLayoutGetPadding(y, YGEdgeBottom) + verticalBorder(y);
    }
}

#endif
