#include "layout/yoga/preferred_size.h"

#include "layout/yoga/display_mode.h"
#include "layout/yoga/flow.h"
#include "layout/yoga/mixed_lengths.h"

#include <yoga/Yoga.h>

#include <cmath>

namespace creact {
    namespace {
        bool isPoint(YGValue v) {
            return v.unit == YGUnitPoint;
        }

        bool isAutoSize(YGValue v) {
            return v.unit == YGUnitAuto || v.unit == YGUnitUndefined;
        }

        float currentAspectRatio(const PrimitiveNode *node) {
            YGNodeConstRef y = node->yoga;
            if (node->layoutSpec.ratioSizedAxis == RatioSizedAxis::None) return YGNodeStyleGetAspectRatio(y);

            return YGNodeStyleGetWidth(y).value / YGNodeStyleGetHeight(y).value;
        }

        void releaseRatioSizedAxis(PrimitiveNode *node) {
            LayoutSpec &spec = node->layoutSpec;
            if (spec.ratioSizedAxis == RatioSizedAxis::Width) YGNodeStyleSetWidthAuto(node->yoga);
            else if (spec.ratioSizedAxis == RatioSizedAxis::Height) YGNodeStyleSetHeightAuto(node->yoga);

            spec.ratioSizedAxis = RatioSizedAxis::None;
        }

        void sizeAxisFromRatio(PrimitiveNode *node, RatioSizedAxis axis, float size) {
            if (axis == RatioSizedAxis::Height) YGNodeStyleSetHeight(node->yoga, size);
            else YGNodeStyleSetWidth(node->yoga, size);

            YGNodeStyleSetAspectRatio(node->yoga, YGUndefined);
            node->layoutSpec.ratioSizedAxis = axis;
        }

        bool isPositivePoint(YGValue v) {
            return isPoint(v) && v.value > 0.0f;
        }

        void applyAspectRatio(PrimitiveNode *node, float ratio) {
            YGNodeRef y = node->yoga;
            YGNodeStyleSetAspectRatio(y, ratio);
            if (std::isnan(ratio)) return;

            const YGValue width = YGNodeStyleGetWidth(y);
            const YGValue height = YGNodeStyleGetHeight(y);
            if (isPositivePoint(width) && isAutoSize(height)) {
                sizeAxisFromRatio(node, RatioSizedAxis::Height, width.value / ratio);
            } else if (isPositivePoint(height) && isAutoSize(width)) {
                sizeAxisFromRatio(node, RatioSizedAxis::Width, height.value * ratio);
            }
        }

        void writeSize(PrimitiveNode *node, MixedLengthProp prop, const Length &length,
                       void (*set)(YGNodeRef, const Length &)) {
            const float ratio = currentAspectRatio(node);
            releaseRatioSizedAxis(node);
            if (!assignMixedLength(node, prop, 0, length)) set(node->yoga, length);

            applyAspectRatio(node, ratio);
        }

        bool isDefiniteHeight(const PrimitiveNode *box);

        bool stretchesAcross(const PrimitiveNode *item, const PrimitiveNode *row) {
            const YGAlign self = YGNodeStyleGetAlignSelf(item->yoga);
            const YGAlign align = self == YGAlignAuto ? YGNodeStyleGetAlignItems(row->yoga) : self;

            return align == YGAlignStretch && YGNodeStyleGetFlexWrap(row->yoga) == YGWrapNoWrap;
        }

        bool flexItemHeightIsDefinite(const PrimitiveNode *item, const PrimitiveNode *container) {
            if (mainAxisIsRow(container) && !stretchesAcross(item, container)) return false;

            return isDefiniteHeight(container);
        }

        bool isDefiniteHeight(const PrimitiveNode *box) {
            const PrimitiveNode *parent = formattingParent(box);
            if (!parent || !parent->yoga) return true;

            if (hasPercentHeight(box)) return isDefiniteHeight(parent);

            if (isPoint(YGNodeStyleGetHeight(box->yoga))) return true;

            if (isFlexContainer(parent->layoutSpec.display)) return flexItemHeightIsDefinite(box, parent);

            return false;
        }

        bool resolvesAsPercent(const PrimitiveNode *node) {
            if (isOutOfFlow(node->layoutSpec.position)) return true;

            const PrimitiveNode *parent = formattingParent(node);

            return !parent || isDefiniteHeight(parent);
        }

        void resolvePercentHeight(PrimitiveNode *node) {
            const bool percent = resolvesAsPercent(node);
            const bool isPercentNow = YGNodeStyleGetHeight(node->yoga).unit == YGUnitPercent;
            if (percent == isPercentNow) return;

            if (percent) YGNodeStyleSetHeightPercent(node->yoga, node->heightPercent);
            else YGNodeStyleSetHeightAuto(node->yoga);
        }
    }

    void writeWidth(PrimitiveNode *node, const Length &length) {
        writeSize(node, MixedLengthProp::Width, length, setWidth);
    }

    void writeHeight(PrimitiveNode *node, const Length &length) {
        const bool percent = length.unit == LengthUnit::Percent;
        node->heightPercent = percent ? length.value : std::nanf("");
        writeSize(node, MixedLengthProp::Height, length, setHeight);
    }

    void writeAspectRatio(PrimitiveNode *node, float ratio) {
        releaseRatioSizedAxis(node);
        applyAspectRatio(node, ratio);
    }

    bool hasPercentHeight(const PrimitiveNode *node) {
        return !std::isnan(node->heightPercent);
    }

    void resolvePercentHeights(std::span<PrimitiveNode *const> nodes) {
        for (PrimitiveNode *node: nodes) {
            if (node->yoga) resolvePercentHeight(node);
        }
    }
}
