#include "layout/yoga/intrinsic_size.h"

#include "layout/text_layout.h"
#include "layout/text_measure.h"
#include "layout/text_metrics.h"
#include "layout/text_style_of.h"
#include "layout/yoga/display_mode.h"
#include "layout/yoga/flow.h"
#include "layout/yoga/yoga_insets.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace creact {
    namespace {
        constexpr float kNone = std::numeric_limits<float>::quiet_NaN();

        bool isSet(float v) {
            return !std::isnan(v);
        }

        size_t axisIndex(SizeAxis axis) {
            return static_cast<size_t>(axis);
        }

        float pointValue(YGValue v) {
            return v.unit == YGUnitPoint && isSet(v.value) ? v.value : kNone;
        }

        float borderBoxStyle(YGNodeConstRef y, YGValue v, SizeAxis axis) {
            const float f = pointValue(v);
            if (!isSet(f)) return f;

            return isContentBox(y) ? f + paddingBorder(y, axis) : f;
        }

        float declaredMin(YGNodeConstRef y, SizeAxis axis, const LayoutSpec &spec) {
            if (!minDeclared(spec, axis)) return kNone;

            const YGValue min = isHorizontal(axis) ? YGNodeStyleGetMinWidth(y) : YGNodeStyleGetMinHeight(y);

            return borderBoxStyle(y, min, axis);
        }

        float marginSum(YGNodeConstRef y, SizeAxis axis) {
            const YGEdge start = isHorizontal(axis) ? YGEdgeLeft : YGEdgeTop;
            const YGEdge end = isHorizontal(axis) ? YGEdgeRight : YGEdgeBottom;
            float total = 0.0f;
            for (YGEdge e: {start, end}) {
                if (YGNodeStyleGetMargin(y, e).unit == YGUnitAuto) continue;

                total += YGNodeLayoutGetMargin(y, e);
            }

            return total;
        }

        TextStyle minContentStyle(const PrimitiveNode::Paint &p) {
            TextStyle s = textStyleOf(p);
            if (s.overflowWrap == OverflowWrapMode::BreakWord) s.overflowWrap = OverflowWrapMode::Normal;

            return s;
        }

        float textMinWidth(PrimitiveNode *n) {
            const PrimitiveNode::Paint &p = n->paint;
            const TextLayoutResult &r = layoutText(measureGlyphsOf(*n), p.textValue, minContentStyle(p), 0.0f,
                                                   n->textCaches().minContent);

            return r.longestLine;
        }

        float measuredWidth(YGNodeRef y) {
            return measureTextOrImage(y, kNone, YGMeasureModeUndefined, kNone, YGMeasureModeUndefined).width;
        }

        float measuredHeightAtCurrentWidth(YGNodeRef y) {
            const float contentW = std::max(0.0f, YGNodeLayoutGetWidth(y) - paddingBorder(y, SizeAxis::Horizontal));

            return measureTextOrImage(y, contentW, YGMeasureModeExactly, kNone, YGMeasureModeUndefined).height;
        }

        float gapAlong(YGNodeConstRef y, bool rowDirection) {
            const float g = YGNodeStyleGetGap(y, rowDirection ? YGGutterColumn : YGGutterRow);
            if (isSet(g)) return g;

            const float all = YGNodeStyleGetGap(y, YGGutterAll);

            return isSet(all) ? all : 0.0f;
        }

        template<class Fn>
        void forEachInFlowChild(PrimitiveNode *n, Fn &&fn) {
            for (PrimitiveNode *c: n->children) {
                if (!c->yoga || !isInFlow(c)) continue;

                if (c->layoutSpec.display == DisplayMode::Contents) forEachInFlowChild(c, fn);
                else fn(c);
            }
        }

        bool isSized(const PrimitiveNode *node) {
            return node && node->yoga && node->layoutSpec.display != DisplayMode::None;
        }
    }

    bool isHorizontal(SizeAxis axis) {
        return axis == SizeAxis::Horizontal;
    }

    float paddingBorder(YGNodeConstRef y, SizeAxis axis) {
        return isHorizontal(axis) ? horizontalPaddingBorder(y) : verticalPaddingBorder(y);
    }

    bool isContentBox(YGNodeConstRef y) {
        return YGNodeStyleGetBoxSizing(y) == YGBoxSizingContentBox;
    }

    float styleSize(YGNodeConstRef y, SizeAxis axis) {
        return borderBoxStyle(y, isHorizontal(axis) ? YGNodeStyleGetWidth(y) : YGNodeStyleGetHeight(y), axis);
    }

    float styleMax(YGNodeConstRef y, SizeAxis axis) {
        return borderBoxStyle(y, isHorizontal(axis) ? YGNodeStyleGetMaxWidth(y) : YGNodeStyleGetMaxHeight(y), axis);
    }

    bool minDeclared(const LayoutSpec &spec, SizeAxis axis) {
        return isHorizontal(axis) ? spec.minWidthSet : spec.minHeightSet;
    }

    float IntrinsicSizes::minContent(PrimitiveNode *node, SizeAxis axis) const {
        if (!isSized(node)) return 0.0f;

        const size_t i = axisIndex(axis);
        const AutoMinState &cached = node->layoutSpec.autoMin();
        if (cached.minContentStamp[i] == passStamp_) return cached.minContent[i];

        const float v = of(node, axis, Kind::MinContent);
        AutoMinState &state = node->layoutSpec.editAutoMin();
        state.minContentStamp[i] = passStamp_;
        state.minContent[i] = v;

        return v;
    }

    float IntrinsicSizes::maxContent(PrimitiveNode *node, SizeAxis axis) const {
        if (!isSized(node)) return 0.0f;

        return of(node, axis, Kind::MaxContent);
    }

    float IntrinsicSizes::of(PrimitiveNode *node, SizeAxis axis, Kind kind) const {
        return hasMeasureFunc(node->type) ? measuredIntrinsic(node, axis, kind) : boxIntrinsic(node, axis, kind);
    }

    float IntrinsicSizes::measuredIntrinsic(PrimitiveNode *node, SizeAxis axis, Kind kind) const {
        YGNodeRef y = node->yoga;
        const float edges = paddingBorder(y, axis);
        if (axis == SizeAxis::Vertical) return measuredHeightAtCurrentWidth(y) + edges;

        if (kind == Kind::MinContent && node->type == PrimitiveType::Text) return textMinWidth(node) + edges;

        if (kind == Kind::MinContent && node->type == PrimitiveType::TextInput) return edges;

        return measuredWidth(y) + edges;
    }

    float IntrinsicSizes::contribution(PrimitiveNode *child, SizeAxis axis, Kind kind) const {
        YGNodeRef y = child->yoga;
        float size = styleSize(y, axis);
        if (!isSet(size)) size = kind == Kind::MinContent ? minContent(child, axis) : maxContent(child, axis);

        const float lo = declaredMin(y, axis, child->layoutSpec);
        const float hi = styleMax(y, axis);
        if (isSet(hi)) size = std::min(size, hi);

        if (isSet(lo)) size = std::max(size, lo);

        return size + marginSum(y, axis);
    }

    float IntrinsicSizes::boxIntrinsic(PrimitiveNode *node, SizeAxis axis, Kind kind) const {
        YGNodeRef y = node->yoga;
        const bool rowDirection = mainAxisIsRow(node);
        const bool wraps = YGNodeStyleGetFlexWrap(y) != YGWrapNoWrap;
        const bool sums = isHorizontal(axis) == rowDirection && (kind == Kind::MaxContent || !wraps);
        float total = 0.0f;
        int count = 0;
        forEachInFlowChild(node, [&](PrimitiveNode *c) {
            const float v = contribution(c, axis, kind);
            if (sums) total += v;
            else total = std::max(total, v);

            ++count;
        });
        if (sums && count > 1) total += gapAlong(y, rowDirection) * float(count - 1);

        return total + paddingBorder(y, axis);
    }
}
