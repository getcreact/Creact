#include "layout/text_measure.h"

#include "layout/image_measure.h"
#include "layout/text_layout.h"
#include "layout/text_metrics.h"
#include "layout/text_run_metrics.h"
#include "layout/text_style_of.h"
#include "layout/yoga/yoga_insets.h"
#include "text_edit/field_size.h"

#include <yoga/Yoga.h>

#include <algorithm>
#include <optional>

namespace creact {
    namespace {
        const PrimitiveNode *primitiveOf(YGNodeConstRef node) {
            return static_cast<const PrimitiveNode *>(YGNodeGetContext(const_cast<YGNodeRef>(node)));
        }

        const TextLayoutCache &layoutMeasured(const PrimitiveNode &n, float width) {
            return layoutNodeText(measureGlyphsOf(n), n, width);
        }

        float wrapWidthOf(float width, YGMeasureMode mode) {
            return mode == YGMeasureModeUndefined ? -1.0f : width;
        }

        float lineAdvanceOf(const PrimitiveNode &n, const TextStyle &style) {
            return textLineAdvance(n.paint, textLineMetrics(measureGlyphsOf(n), style));
        }

        YGSize measureText(const PrimitiveNode &n, float width, YGMeasureMode widthMode) {
            const TextLayoutCache &laid = layoutMeasured(n, wrapWidthOf(width, widthMode));
            const TextLayoutResult &r = laid.result;
            if (!r.runMetrics.empty()) return {r.longestLine, r.height};

            return {r.longestLine, lineAdvanceOf(n, laid.style) * float(r.lines.size())};
        }

        YGSize measureTextInput(const PrimitiveNode &n, float width, YGMeasureMode widthMode) {
            const std::optional<text_edit::FieldSize> field = text_edit::fieldIntrinsicSize(
                n, measureGlyphsOf(n), wrapWidthOf(width, widthMode), widthMode == YGMeasureModeExactly);
            if (field) return {field->width, field->height};

            return {widthMode == YGMeasureModeExactly ? width : 0.0f, lineAdvanceOf(n, textStyleOf(n.paint))};
        }

        float constrain(float size, float limit, YGMeasureMode mode) {
            if (mode == YGMeasureModeExactly) return limit;

            if (mode == YGMeasureModeAtMost && size > limit) return limit;

            return size;
        }

        YGSize measureSvg(const PrimitiveNode &n, float width, YGMeasureMode widthMode, float height,
                          YGMeasureMode heightMode) {
            const MediaState::SvgContent &svg = n.media().svg;

            return fitIntrinsicSize(n, {svg.intrinsicW, svg.intrinsicH}, width, widthMode, height, heightMode);
        }

        bool isReplaced(PrimitiveType type) {
            return type == PrimitiveType::Svg || type == PrimitiveType::Image;
        }

        float contentWidthOf(YGNodeConstRef node, float boxWidth) {
            return std::max(0.0f, boxWidth - horizontalPaddingBorder(node));
        }

        float firstLineBaseline(const PrimitiveNode &n, float contentWidth) {
            if (n.type == PrimitiveType::Text && !n.paint.text.spans.empty()) {
                return layoutMeasured(n, contentWidth).result.lines.front().baseline;
            }

            return textBaselineInLine(n.paint, textLineMetrics(measureGlyphsOf(n), textStyleOf(n.paint)));
        }

        YGSize intrinsicSize(const PrimitiveNode &n, float width, YGMeasureMode widthMode, float height,
                             YGMeasureMode heightMode) {
            switch (n.type) {
                case PrimitiveType::Svg: return measureSvg(n, width, widthMode, height, heightMode);
                case PrimitiveType::Image: return measureImage(n, width, widthMode, height, heightMode);
                case PrimitiveType::Text: return measureText(n, width, widthMode);
                case PrimitiveType::TextInput: return measureTextInput(n, width, widthMode);
                default: return {0, 0};
            }
        }
    }

    YGSize measureTextOrImage(YGNodeConstRef node, float width, YGMeasureMode widthMode, float height,
                              YGMeasureMode heightMode) {
        const PrimitiveNode *prim = primitiveOf(node);
        if (!prim) return {0, 0};

        const YGSize size = intrinsicSize(*prim, width, widthMode, height, heightMode);
        if (isReplaced(prim->type)) return size;

        return {constrain(size.width, width, widthMode), constrain(size.height, height, heightMode)};
    }

    float textBaseline(YGNodeConstRef node, float boxWidth, float) {
        const PrimitiveNode *prim = primitiveOf(node);
        if (!prim) return 0.0f;

        const float top = paddingBorderAt(node, YGEdgeTop);

        return top + firstLineBaseline(*prim, contentWidthOf(node, boxWidth));
    }

    void noteTextDirtied(YGNodeConstRef node) {
        if (const PrimitiveNode *prim = primitiveOf(node)) ++prim->textCaches().revision;
    }
}
