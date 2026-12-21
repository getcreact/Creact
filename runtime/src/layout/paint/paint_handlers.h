#ifndef CREACT_LAYOUT_PAINT_PAINT_HANDLERS_H
#define CREACT_LAYOUT_PAINT_PAINT_HANDLERS_H

#include "layout/paint/border_geometry.h"
#include "layout/paint/paint_key.h"
#include "render/primitive_node.h"

namespace creact {
    void applyBackground(PrimitiveNode *node, PaintKey key, const PropValue &v);

    void applyTextColor(PrimitiveNode *node, const PropValue &v);

    void applyBorderColor(PrimitiveNode *node, const PropValue &v);

    void applyBorderSideColor(PrimitiveNode *node, BorderSide side, const PropValue &v);

    void applyImageTint(PrimitiveNode *node, const PropValue &v);

    void applyPlaceholderColor(PrimitiveNode *node, const PropValue &v);

    void applySelectionColor(PrimitiveNode *node, const PropValue &v);

    void applyBorderWidth(PrimitiveNode *node, const PropValue &v);

    void applyBorderSideWidth(PrimitiveNode *node, BorderSide side, const PropValue &v);

    void applyBorderRadius(PrimitiveNode *node, const PropValue &v);

    void applyCornerRadius(PrimitiveNode *node, Corner corner, const PropValue &v);

    void applyFontSize(PrimitiveNode *node, const PropValue &v);

    void applyFontFamily(PrimitiveNode *node, const PropValue &v);

    void applyFontWeight(PrimitiveNode *node, const PropValue &v);

    void applyLetterSpacing(PrimitiveNode *node, const PropValue &v);

    void applyLineHeight(PrimitiveNode *node, const PropValue &v);

    void applyTextAlign(PrimitiveNode *node, const PropValue &v);

    void applyTextTransform(PrimitiveNode *node, const PropValue &v);

    void applyWhiteSpace(PrimitiveNode *node, const PropValue &v);

    void applyTextOverflow(PrimitiveNode *node, const PropValue &v);

    void applyTextValue(PrimitiveNode *node, const PropValue &v);

    void applyPlaceholder(PrimitiveNode *node, const PropValue &v);

    void applyCaretPos(PrimitiveNode *node, const PropValue &v);

    void applyFocused(PrimitiveNode *node, const PropValue &v);

    void applySecure(PrimitiveNode *node, const PropValue &v);

    void applyMultiline(PrimitiveNode *node, const PropValue &v);

    void applyHyphens(PrimitiveNode *node, const PropValue &v);

    void applyTextAlignLast(PrimitiveNode *node, const PropValue &v);

    void applyTextIndent(PrimitiveNode *node, const PropValue &v);

    void applyWordSpacing(PrimitiveNode *node, const PropValue &v);

    void applyImageAsset(PrimitiveNode *node, const PropValue &v);

    void applyUv(PrimitiveNode *node, const PropValue &v);

    void applySlices(PrimitiveNode *node, const PropValue &v);

    void applyAssetSize(PrimitiveNode *node, const PropValue &v);

    void applySvgMarkup(PrimitiveNode *node, const PropValue &v);

    void applyOpacity(PrimitiveNode *node, const PropValue &v);

    void applyMixBlendMode(PrimitiveNode *node, const PropValue &v);

    void applyTransform(PrimitiveNode *node, const PropValue &v);

    void applyBoxShadow(PrimitiveNode *node, const PropValue &v);

    void applyTextShadow(PrimitiveNode *node, const PropValue &v);

    void applyFilter(PrimitiveNode *node, const PropValue &v);

    void applyZIndex(PrimitiveNode *node, const PropValue &v);

    void applyCursor(PrimitiveNode *node, const PropValue &v);

    void applyPointerEvents(PrimitiveNode *node, const PropValue &v);

    void applyCaretColor(PrimitiveNode *node, const PropValue &v);

    void applyFontStyle(PrimitiveNode *node, const PropValue &v);

    void applyLineClamp(PrimitiveNode *node, const PropValue &v);

    void applyOverflowWrap(PrimitiveNode *node, const PropValue &v);

    void applyTabSize(PrimitiveNode *node, const PropValue &v);

    void applyTextDecoration(PrimitiveNode *node, const PropValue &v);

    void applyTextDecorationColor(PrimitiveNode *node, const PropValue &v);

    void applyTextDecorationLine(PrimitiveNode *node, const PropValue &v);

    void applyTextDecorationStyle(PrimitiveNode *node, const PropValue &v);

    void applyTextDecorationThickness(PrimitiveNode *node, const PropValue &v);

    void applyTextUnderlineOffset(PrimitiveNode *node, const PropValue &v);

    void applyVerticalAlign(PrimitiveNode *node, const PropValue &v);

    void applyWordBreak(PrimitiveNode *node, const PropValue &v);

    void applyAccentColor(PrimitiveNode *node, const PropValue &v);

    void applyBackdropFilter(PrimitiveNode *node, const PropValue &v);

    void applyBlur(PrimitiveNode *node, const PropValue &v);

    void applyBorderStyle(PrimitiveNode *node, const PropValue &v);

    void applyBorderSideStyle(PrimitiveNode *node, BorderSide side, const PropValue &v);

    void applyClipPath(PrimitiveNode *node, const PropValue &v);

    void applyIsolation(PrimitiveNode *node, const PropValue &v);

    void applyObjectFit(PrimitiveNode *node, const PropValue &v);

    void applyObjectPosition(PrimitiveNode *node, const PropValue &v);

    void applyOutline(PrimitiveNode *node, const PropValue &v);

    void applyOutlineColor(PrimitiveNode *node, const PropValue &v);

    void applyOutlineOffset(PrimitiveNode *node, const PropValue &v);

    void applyOutlineStyle(PrimitiveNode *node, const PropValue &v);

    void applyOutlineWidth(PrimitiveNode *node, const PropValue &v);

    void applyVisibility(PrimitiveNode *node, const PropValue &v);

    void applyRotate(PrimitiveNode *node, const PropValue &v);

    void applyScale(PrimitiveNode *node, const PropValue &v);

    void applyTransformOrigin(PrimitiveNode *node, const PropValue &v);

    void applyTranslate(PrimitiveNode *node, const PropValue &v);

    void applyOverscrollBehavior(PrimitiveNode *node, const PropValue &v);

    void applyOverscrollBehaviorX(PrimitiveNode *node, const PropValue &v);

    void applyOverscrollBehaviorY(PrimitiveNode *node, const PropValue &v);

    void applyScrollBehavior(PrimitiveNode *node, const PropValue &v);

    void applyScrollbarColor(PrimitiveNode *node, const PropValue &v);

    void applyScrollbarGutter(PrimitiveNode *node, const PropValue &v);

    void applyScrollbarWidth(PrimitiveNode *node, const PropValue &v);

    void applyScrollY(PrimitiveNode *node, const PropValue &v);

    void applyTouchAction(PrimitiveNode *node, const PropValue &v);

    void applyUserSelect(PrimitiveNode *node, const PropValue &v);
}

#endif
