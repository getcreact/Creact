#include "layout/yoga/mixed_lengths.h"

#include "layout/layout_context.h"
#include "layout/yoga/box_sizing.h"
#include "layout/yoga/length_expr.h"
#include "layout/yoga/percent_base.h"
#include "layout/yoga/yoga_lengths.h"

#include <yoga/Yoga.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>

namespace creact {
    namespace {
        LayoutSize viewportOf(const PrimitiveNode *node) {
            const LayoutContext *context = layoutContextOf(node->yoga);

            return context ? context->viewport : LayoutSize{};
        }

        float resolveValue(const MixedLengthSlot &s, float base, LayoutSize viewport) {
            if (s.expr) return s.expr->eval(LengthContext{base, viewport.w, viewport.h});

            return s.value.resolve(base);
        }

        float resolveAgainstWidth(const MixedLengthSlot &s, LayoutSize base, LayoutSize viewport) {
            return resolveValue(s, base.w, viewport);
        }

        float resolveAgainstHeight(const MixedLengthSlot &s, LayoutSize base, LayoutSize viewport) {
            return resolveValue(s, base.h, viewport);
        }

        float nonNegative(float v) {
            return std::max(0.0f, v);
        }

        bool isVerticalEdge(int edge) {
            return edge == YGEdgeTop || edge == YGEdgeBottom || edge == YGEdgeVertical;
        }

        void writePosition(PrimitiveNode *node, const MixedLengthSlot &s, LayoutSize base, LayoutSize vp) {
            YGNodeRef n = node->yoga;
            if (s.edge == YGEdgeAll) {
                YGNodeStyleSetPosition(n, YGEdgeHorizontal, resolveAgainstWidth(s, base, vp));
                YGNodeStyleSetPosition(n, YGEdgeVertical, resolveAgainstHeight(s, base, vp));

                return;
            }

            const float offset = isVerticalEdge(s.edge) ? resolveAgainstHeight(s, base, vp)
                                                        : resolveAgainstWidth(s, base, vp);
            YGNodeStyleSetPosition(n, static_cast<YGEdge>(s.edge), offset);
        }

        bool writesColumnGap(const PrimitiveNode *node, int gutter) {
            return gutter == YGGutterColumn || (gutter == YGGutterAll && !node->columnGapSet);
        }

        bool writesRowGap(const PrimitiveNode *node, int gutter) {
            return gutter == YGGutterRow || (gutter == YGGutterAll && !node->rowGapSet);
        }

        void writeGap(PrimitiveNode *node, const MixedLengthSlot &s, LayoutSize base, LayoutSize vp) {
            if (writesColumnGap(node, s.edge)) {
                YGNodeStyleSetGap(node->yoga, YGGutterColumn, nonNegative(resolveAgainstWidth(s, base, vp)));
            }

            if (writesRowGap(node, s.edge)) {
                YGNodeStyleSetGap(node->yoga, YGGutterRow, nonNegative(resolveAgainstHeight(s, base, vp)));
            }
        }

        bool resolvesAgainstHeight(MixedLengthProp prop) {
            return prop == MixedLengthProp::Height || prop == MixedLengthProp::MinHeight ||
                   prop == MixedLengthProp::MaxHeight;
        }

        float resolveForProp(const MixedLengthSlot &s, LayoutSize base, LayoutSize vp) {
            return resolvesAgainstHeight(s.prop) ? resolveAgainstHeight(s, base, vp) : resolveAgainstWidth(s, base, vp);
        }

        void writeBoxValue(YGNodeRef n, const MixedLengthSlot &s, float v) {
            const auto edge = static_cast<YGEdge>(s.edge);
            switch (s.prop) {
                case MixedLengthProp::Width: return YGNodeStyleSetWidth(n, nonNegative(v));
                case MixedLengthProp::Height: return YGNodeStyleSetHeight(n, nonNegative(v));
                case MixedLengthProp::MinWidth: return YGNodeStyleSetMinWidth(n, nonNegative(v));
                case MixedLengthProp::MinHeight: return YGNodeStyleSetMinHeight(n, nonNegative(v));
                case MixedLengthProp::MaxWidth: return YGNodeStyleSetMaxWidth(n, nonNegative(v));
                case MixedLengthProp::MaxHeight: return YGNodeStyleSetMaxHeight(n, nonNegative(v));
                case MixedLengthProp::FlexBasis: return YGNodeStyleSetFlexBasis(n, nonNegative(v));
                case MixedLengthProp::Padding: return YGNodeStyleSetPadding(n, edge, nonNegative(v));
                case MixedLengthProp::Margin: return YGNodeStyleSetMargin(n, edge, v);
                case MixedLengthProp::Position:
                case MixedLengthProp::Gap: return;
            }
        }

        void writeSlot(PrimitiveNode *node, const MixedLengthSlot &s, LayoutSize base, LayoutSize vp) {
            if (s.prop == MixedLengthProp::Position) return writePosition(node, s, base, vp);

            if (s.prop == MixedLengthProp::Gap) return writeGap(node, s, base, vp);

            writeBoxValue(node->yoga, s, resolveForProp(s, base, vp));
            if (s.prop == MixedLengthProp::Padding) syncBoxSizing(node);
        }

        void clearSplitWrites(PrimitiveNode *node, const MixedLengthSlot &s) {
            YGNodeRef n = node->yoga;
            if (s.prop == MixedLengthProp::Position && s.edge == YGEdgeAll) {
                YGNodeStyleSetPosition(n, YGEdgeHorizontal, YGUndefined);
                YGNodeStyleSetPosition(n, YGEdgeVertical, YGUndefined);
            } else if (s.prop == MixedLengthProp::Gap && s.edge == YGGutterAll) {
                if (writesColumnGap(node, s.edge)) YGNodeStyleSetGap(n, YGGutterColumn, YGUndefined);

                if (writesRowGap(node, s.edge)) YGNodeStyleSetGap(n, YGGutterRow, YGUndefined);
            }
        }

        std::vector<MixedLengthSlot>::iterator findSlot(PrimitiveNode *node, MixedLengthProp prop, int edge) {
            return std::find_if(node->mixedLengths.begin(), node->mixedLengths.end(),
                                [&](const MixedLengthSlot &s) { return s.prop == prop && s.edge == edge; });
        }

        void clearSlot(PrimitiveNode *node, MixedLengthProp prop, int edge) {
            const auto it = findSlot(node, prop, edge);
            if (it == node->mixedLengths.end()) return;

            clearSplitWrites(node, *it);
            node->mixedLengths.erase(it);
        }

        bool resolveSlot(PrimitiveNode *node, MixedLengthSlot &s, LayoutSize viewport) {
            const LayoutSize base = percentBaseFor(node->yoga, s.prop, viewport);
            const bool baseSame = base.w == s.baseW && base.h == s.baseH;
            const bool viewportSame = !s.expr || (viewport.w == s.viewportW && viewport.h == s.viewportH);
            if (baseSame && viewportSame) return false;

            s.baseW = base.w;
            s.baseH = base.h;
            s.viewportW = viewport.w;
            s.viewportH = viewport.h;
            writeSlot(node, s, base, viewport);

            return true;
        }

        bool resolveNode(PrimitiveNode *node, LayoutSize viewport) {
            bool changed = false;
            for (MixedLengthSlot &s: node->mixedLengths) changed = resolveSlot(node, s, viewport) || changed;

            return changed;
        }

        MixedLengthSlot &slotFor(PrimitiveNode *node, MixedLengthProp prop, int edge) {
            const auto it = findSlot(node, prop, edge);
            if (it != node->mixedLengths.end()) return *it;

            MixedLengthSlot slot;
            slot.prop = prop;
            slot.edge = edge;
            node->mixedLengths.push_back(slot);

            return node->mixedLengths.back();
        }
    }

    bool assignMixedLength(PrimitiveNode *node, MixedLengthProp prop, int edge, const Length &length) {
        if (length.unit != LengthUnit::Mixed && length.unit != LengthUnit::Expr) {
            clearSlot(node, prop, edge);

            return false;
        }

        MixedLengthSlot &slot = slotFor(node, prop, edge);
        slot.value = length.mixed;
        slot.expr = length.expr;
        slot.baseW = std::numeric_limits<float>::quiet_NaN();
        slot.viewportW = std::numeric_limits<float>::quiet_NaN();
        resolveSlot(node, slot, viewportOf(node));

        return true;
    }

    void noteSpecificGap(PrimitiveNode *node, int gutter, bool isSet) {
        (gutter == YGGutterRow ? node->rowGapSet : node->columnGapSet) = isSet;
        if (isSet) return;

        const auto it = findSlot(node, MixedLengthProp::Gap, YGGutterAll);
        if (it != node->mixedLengths.end() && !std::isnan(it->baseW)) {
            writeSlot(node, *it, LayoutSize{it->baseW, it->baseH}, LayoutSize{it->viewportW, it->viewportH});
        }
    }

    bool resolveMixedLengths(std::span<PrimitiveNode *const> nodes, LayoutSize viewport) {
        bool changed = false;
        for (PrimitiveNode *node: nodes) changed = resolveNode(node, viewport) || changed;

        return changed;
    }
}
