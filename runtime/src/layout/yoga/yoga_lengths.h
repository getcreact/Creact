#ifndef CREACT_LAYOUT_YOGA_YOGA_LENGTHS_H
#define CREACT_LAYOUT_YOGA_YOGA_LENGTHS_H

#include "render/primitive_node.h"
#include "render/style/length_percentage.h"

#include <yoga/Yoga.h>

#include <memory>

namespace creact {
    struct LengthExpr;

    enum class LengthUnit { Point, Percent, Mixed, Expr, Auto, Reset, Invalid };

    struct Length {
        LengthUnit unit = LengthUnit::Invalid;
        float value = 0;
        LengthPercentage mixed;
        std::shared_ptr<const LengthExpr> expr;
    };

    Length decodeLength(const PropValue &v);

    void setPadding(YGNodeRef n, YGEdge edge, const Length &l);

    void setMargin(YGNodeRef n, YGEdge edge, const Length &l);

    void setPosition(YGNodeRef n, YGEdge edge, const Length &l);

    void setWidth(YGNodeRef n, const Length &l);

    void setHeight(YGNodeRef n, const Length &l);

    void setMinWidth(YGNodeRef n, const Length &l);

    void setMinHeight(YGNodeRef n, const Length &l);

    void setMaxWidth(YGNodeRef n, const Length &l);

    void setMaxHeight(YGNodeRef n, const Length &l);

    void setFlexBasis(YGNodeRef n, const Length &l);

    void setGap(YGNodeRef n, YGGutter gutter, const Length &l);
}

#endif
