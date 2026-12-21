#include "layout/yoga/inset_style.h"

#include "layout/yoga/display_mode.h"
#include "layout/yoga/flow.h"
#include "layout/yoga/layout_defaults.h"
#include "layout/yoga/length_expr.h"
#include "layout/yoga/mixed_lengths.h"
#include "layout/yoga/yoga_lengths.h"

#include <yoga/Yoga.h>

#include <memory>
#include <string>
#include <utility>

namespace creact {
    namespace {
        constexpr YGEdge kInsetEdges[] = {YGEdgeTop, YGEdgeRight, YGEdgeBottom, YGEdgeLeft, YGEdgeAll};
        const Length kResetLength{LengthUnit::Reset, 0};

        std::shared_ptr<const LengthExpr> exprOf(const Length &l) {
            LengthExpr e;
            switch (l.unit) {
                case LengthUnit::Point: e.linear.px = l.value; break;
                case LengthUnit::Percent: e.linear.percent = l.value; break;
                case LengthUnit::Mixed:
                    e.linear.px = l.mixed.px;
                    e.linear.percent = l.mixed.percent;
                    break;
                case LengthUnit::Expr: return l.expr;
                default: return nullptr;
            }

            return std::make_shared<const LengthExpr>(std::move(e));
        }

        void writeInset(PrimitiveNode *n, InsetSide side, const Length &l) {
            const YGEdge edge = kInsetEdges[static_cast<size_t>(side)];
            if (!assignMixedLength(n, MixedLengthProp::Position, edge, l)) setPosition(n->yoga, edge, l);
        }

        void storeInsetExpr(LayoutSpec &spec, InsetSide side, std::shared_ptr<const LengthExpr> expr) {
            if (expr || spec.hasInsets()) spec.editInsets().expr(side) = std::move(expr);
        }

        void storeInsetValue(LayoutSpec &spec, InsetSide side, const PropValue &v) {
            if (!std::holds_alternative<std::monostate>(v) || spec.hasInsets()) spec.editInsets().value(side) = v;
        }

        void applyInset(PrimitiveNode *n, InsetSide side, const Length &l) {
            if (n->layoutSpec.position != PositionMode::Sticky) return writeInset(n, side, l);

            storeInsetExpr(n->layoutSpec, side, exprOf(l));
            writeInset(n, side, kResetLength);
        }

        void reapplyInsets(PrimitiveNode *n) {
            for (const InsetSide side:
                 {InsetSide::All, InsetSide::Top, InsetSide::Right, InsetSide::Bottom, InsetSide::Left}) {
                storeInsetExpr(n->layoutSpec, side, nullptr);
                applyInset(n, side, decodeLength(n->layoutSpec.insets().value(side)));
            }
        }

        YGPositionType yogaPositionType(PositionMode m) {
            switch (m) {
                case PositionMode::Static: return YGPositionTypeStatic;
                case PositionMode::Absolute:
                case PositionMode::Fixed: return YGPositionTypeAbsolute;
                case PositionMode::Relative:
                case PositionMode::Sticky: return YGPositionTypeRelative;
            }

            return YGPositionTypeStatic;
        }

        bool isSticky(PositionMode m) {
            return m == PositionMode::Sticky;
        }
    }

    void applyInsetStyle(PrimitiveNode *node, InsetSide side, const PropValue &v) {
        storeInsetValue(node->layoutSpec, side, v);
        applyInset(node, side, decodeLength(v));
    }

    void applyPositionStyle(PrimitiveNode *node, const PropValue &v) {
        const auto *s = std::get_if<std::string>(&v);
        const PositionMode previous = node->layoutSpec.position;
        const PositionMode next = s ? parsePositionMode(*s) : defaultPosition(node);
        node->layoutSpec.position = next;

        YGNodeStyleSetPositionType(node->yoga, yogaPositionType(next));
        if (isSticky(previous) != isSticky(next)) reapplyInsets(node);

        if (isOutOfFlow(previous) != isOutOfFlow(next)) resolveAfterTreeChange(node->parent, node);
    }
}
