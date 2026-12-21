#include "layout/animation/animated_length.h"

#include "core/math.h"

#include <cmath>

namespace creact {
    namespace {
        using P = AnimatableProp;

        enum class Unit : uint8_t { Undefined = 0, Point, Percent, Auto };

        LengthAccess sizeAccess(LengthSlot slot) {
            return {slot};
        }

        LengthAccess edgeAccess(LengthSlot slot, YGEdge edge) {
            return {slot, edge};
        }

        LengthAccess gapAccess(YGGutter gutter) {
            return {LengthSlot::Gap, YGEdgeAll, gutter};
        }

        bool allowsNegative(const LengthAccess &a) {
            return a.slot == LengthSlot::Position || a.slot == LengthSlot::Margin;
        }

        bool undefinedIsZero(const LengthAccess &a) {
            return a.slot == LengthSlot::MinWidth || a.slot == LengthSlot::MinHeight || a.slot == LengthSlot::Margin ||
                   a.slot == LengthSlot::Padding || a.slot == LengthSlot::Gap;
        }

        Unit unitOf(YGUnit u) {
            switch (u) {
                case YGUnitPoint: return Unit::Point;
                case YGUnitPercent: return Unit::Percent;
                case YGUnitAuto: return Unit::Auto;
                default: return Unit::Undefined;
            }
        }

        Unit unitOf(const AnimatedValue &v) {
            return static_cast<Unit>(v.layoutUnit);
        }

        YGEdge axisEdgeOf(YGEdge side) {
            return side == YGEdgeLeft || side == YGEdgeRight ? YGEdgeHorizontal : YGEdgeVertical;
        }

        template<YGValue (*Get)(YGNodeConstRef, YGEdge)>
        YGValue readEffectiveEdge(YGNodeConstRef y, YGEdge side) {
            for (const YGEdge edge: {side, axisEdgeOf(side), YGEdgeAll}) {
                const YGValue v = Get(y, edge);
                if (v.unit != YGUnitUndefined) return v;
            }

            return YGValueUndefined;
        }

        YGValue readEffectiveGap(YGNodeConstRef y, YGGutter gutter) {
            float g = YGNodeStyleGetGap(y, gutter);
            if (std::isnan(g)) g = YGNodeStyleGetGap(y, YGGutterAll);

            return std::isnan(g) ? YGValueUndefined : YGValue{g, YGUnitPoint};
        }

        YGValue readYoga(YGNodeConstRef y, const LengthAccess &a) {
            switch (a.slot) {
                case LengthSlot::Width: return YGNodeStyleGetWidth(y);
                case LengthSlot::Height: return YGNodeStyleGetHeight(y);
                case LengthSlot::MinWidth: return YGNodeStyleGetMinWidth(y);
                case LengthSlot::MinHeight: return YGNodeStyleGetMinHeight(y);
                case LengthSlot::MaxWidth: return YGNodeStyleGetMaxWidth(y);
                case LengthSlot::MaxHeight: return YGNodeStyleGetMaxHeight(y);
                case LengthSlot::Position: return readEffectiveEdge<YGNodeStyleGetPosition>(y, a.edge);
                case LengthSlot::Margin: return readEffectiveEdge<YGNodeStyleGetMargin>(y, a.edge);
                case LengthSlot::Padding: return readEffectiveEdge<YGNodeStyleGetPadding>(y, a.edge);
                case LengthSlot::Gap: return readEffectiveGap(y, a.gutter);
                case LengthSlot::FlexBasis: return YGNodeStyleGetFlexBasis(y);
                case LengthSlot::None: break;
            }

            return YGValueUndefined;
        }

        void writeYoga(YGNodeRef y, const LengthAccess &a, float v, Unit unit) {
            const bool percent = unit == Unit::Percent;
            const bool point = unit == Unit::Point;
            const bool isAuto = unit == Unit::Auto;
            const float pointOrUnset = point ? v : YGUndefined;
            switch (a.slot) {
                case LengthSlot::Width:
                    return percent ? YGNodeStyleSetWidthPercent(y, v)
                           : point ? YGNodeStyleSetWidth(y, v)
                                   : YGNodeStyleSetWidthAuto(y);
                case LengthSlot::Height:
                    return percent ? YGNodeStyleSetHeightPercent(y, v)
                           : point ? YGNodeStyleSetHeight(y, v)
                                   : YGNodeStyleSetHeightAuto(y);
                case LengthSlot::FlexBasis:
                    return percent ? YGNodeStyleSetFlexBasisPercent(y, v)
                           : point ? YGNodeStyleSetFlexBasis(y, v)
                                   : YGNodeStyleSetFlexBasisAuto(y);
                case LengthSlot::MinWidth:
                    return percent ? YGNodeStyleSetMinWidthPercent(y, v) : YGNodeStyleSetMinWidth(y, pointOrUnset);
                case LengthSlot::MinHeight:
                    return percent ? YGNodeStyleSetMinHeightPercent(y, v) : YGNodeStyleSetMinHeight(y, pointOrUnset);
                case LengthSlot::MaxWidth:
                    return percent ? YGNodeStyleSetMaxWidthPercent(y, v) : YGNodeStyleSetMaxWidth(y, pointOrUnset);
                case LengthSlot::MaxHeight:
                    return percent ? YGNodeStyleSetMaxHeightPercent(y, v) : YGNodeStyleSetMaxHeight(y, pointOrUnset);
                case LengthSlot::Position:
                    return percent  ? YGNodeStyleSetPositionPercent(y, a.edge, v)
                           : isAuto ? YGNodeStyleSetPositionAuto(y, a.edge)
                                    : YGNodeStyleSetPosition(y, a.edge, pointOrUnset);
                case LengthSlot::Margin:
                    return percent  ? YGNodeStyleSetMarginPercent(y, a.edge, v)
                           : isAuto ? YGNodeStyleSetMarginAuto(y, a.edge)
                                    : YGNodeStyleSetMargin(y, a.edge, pointOrUnset);
                case LengthSlot::Padding:
                    return percent ? YGNodeStyleSetPaddingPercent(y, a.edge, v)
                                   : YGNodeStyleSetPadding(y, a.edge, pointOrUnset);
                case LengthSlot::Gap:
                    return percent ? YGNodeStyleSetGapPercent(y, a.gutter, v)
                                   : YGNodeStyleSetGap(y, a.gutter, pointOrUnset);
                case LengthSlot::None: return;
            }
        }

        AnimatedValue lerpable(const LengthAccess &a, AnimatedValue v) {
            if (undefinedIsZero(a) && unitOf(v) == Unit::Undefined) {
                v.layoutUnit = static_cast<uint8_t>(Unit::Point);
                v.scalar = 0;
            }

            return v;
        }

        bool isInterpolableUnit(Unit u) {
            return u == Unit::Point || u == Unit::Percent;
        }
    }

    LengthAccess lengthAccessOf(AnimatableProp prop) {
        switch (prop) {
            case P::Width: return sizeAccess(LengthSlot::Width);
            case P::Height: return sizeAccess(LengthSlot::Height);
            case P::MinWidth: return sizeAccess(LengthSlot::MinWidth);
            case P::MinHeight: return sizeAccess(LengthSlot::MinHeight);
            case P::MaxWidth: return sizeAccess(LengthSlot::MaxWidth);
            case P::MaxHeight: return sizeAccess(LengthSlot::MaxHeight);
            case P::Top: return edgeAccess(LengthSlot::Position, YGEdgeTop);
            case P::Right: return edgeAccess(LengthSlot::Position, YGEdgeRight);
            case P::Bottom: return edgeAccess(LengthSlot::Position, YGEdgeBottom);
            case P::Left: return edgeAccess(LengthSlot::Position, YGEdgeLeft);
            case P::MarginTop: return edgeAccess(LengthSlot::Margin, YGEdgeTop);
            case P::MarginRight: return edgeAccess(LengthSlot::Margin, YGEdgeRight);
            case P::MarginBottom: return edgeAccess(LengthSlot::Margin, YGEdgeBottom);
            case P::MarginLeft: return edgeAccess(LengthSlot::Margin, YGEdgeLeft);
            case P::PaddingTop: return edgeAccess(LengthSlot::Padding, YGEdgeTop);
            case P::PaddingRight: return edgeAccess(LengthSlot::Padding, YGEdgeRight);
            case P::PaddingBottom: return edgeAccess(LengthSlot::Padding, YGEdgeBottom);
            case P::PaddingLeft: return edgeAccess(LengthSlot::Padding, YGEdgeLeft);
            case P::RowGap: return gapAccess(YGGutterRow);
            case P::ColumnGap: return gapAccess(YGGutterColumn);
            case P::FlexBasis: return sizeAccess(LengthSlot::FlexBasis);
            default: return {};
        }
    }

    AnimatedValue readAnimatedLength(YGNodeConstRef y, const LengthAccess &access) {
        const YGValue value = readYoga(y, access);
        AnimatedValue v;
        v.scalar = std::isnan(value.value) ? 0.0f : value.value;
        v.layoutUnit = static_cast<uint8_t>(unitOf(value.unit));

        return v;
    }

    void writeAnimatedLength(YGNodeRef y, const LengthAccess &access, const AnimatedValue &value) {
        writeYoga(y, access, value.scalar, unitOf(value));
    }

    bool sameAnimatedLength(const LengthAccess &access, const AnimatedValue &a, const AnimatedValue &b) {
        const AnimatedValue x = lerpable(access, a);
        const AnimatedValue y = lerpable(access, b);

        return x.layoutUnit == y.layoutUnit && (!isInterpolableUnit(unitOf(x)) || x.scalar == y.scalar);
    }

    bool canInterpolateLength(const LengthAccess &access, const AnimatedValue &from, const AnimatedValue &to) {
        const AnimatedValue x = lerpable(access, from);
        const AnimatedValue y = lerpable(access, to);
        if (!isInterpolableUnit(unitOf(x)) || !isInterpolableUnit(unitOf(y))) return false;

        return x.layoutUnit == y.layoutUnit || x.scalar == 0.0f || y.scalar == 0.0f;
    }

    AnimatedValue interpolateLength(const LengthAccess &access, const AnimatedValue &from, const AnimatedValue &to,
                                    float t) {
        AnimatedValue x = lerpable(access, from);
        AnimatedValue y = lerpable(access, to);
        if (x.layoutUnit != y.layoutUnit) {
            if (x.scalar == 0.0f) x.layoutUnit = y.layoutUnit;
            else y.layoutUnit = x.layoutUnit;
        }

        AnimatedValue v = to;
        v.layoutUnit = y.layoutUnit;
        v.scalar = allowsNegative(access) ? lerp(x.scalar, y.scalar, t) : lerpNonNegative(x.scalar, y.scalar, t);

        return v;
    }
}
