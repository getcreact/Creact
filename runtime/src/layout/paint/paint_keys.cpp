#include "layout/paint/paint_keys.h"

#include "layout/paint/paint_handlers.h"
#include "layout/text_spans.h"

namespace creact {
#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic error "-Wswitch"
#elif defined(_MSC_VER)
#pragma warning(push)
#pragma warning(error : 4062)
#endif
    void applyPaintKey(PrimitiveNode *node, PaintKey key, const PropValue &v) {
        switch (key) {
            case PaintKey::Background:
            case PaintKey::BackgroundColor:
            case PaintKey::BackgroundImage: return applyBackground(node, key, v);
            case PaintKey::Color:
            case PaintKey::TextColor: return applyTextColor(node, v);
            case PaintKey::BorderColor: return applyBorderColor(node, v);
            case PaintKey::BorderTopColor: return applyBorderSideColor(node, BorderSide::Top, v);
            case PaintKey::BorderRightColor: return applyBorderSideColor(node, BorderSide::Right, v);
            case PaintKey::BorderBottomColor: return applyBorderSideColor(node, BorderSide::Bottom, v);
            case PaintKey::BorderLeftColor: return applyBorderSideColor(node, BorderSide::Left, v);
            case PaintKey::ImageTint: return applyImageTint(node, v);
            case PaintKey::PlaceholderColor: return applyPlaceholderColor(node, v);
            case PaintKey::SelectionColor: return applySelectionColor(node, v);
            case PaintKey::BorderWidth: return applyBorderWidth(node, v);
            case PaintKey::BorderTopWidth: return applyBorderSideWidth(node, BorderSide::Top, v);
            case PaintKey::BorderRightWidth: return applyBorderSideWidth(node, BorderSide::Right, v);
            case PaintKey::BorderBottomWidth: return applyBorderSideWidth(node, BorderSide::Bottom, v);
            case PaintKey::BorderLeftWidth: return applyBorderSideWidth(node, BorderSide::Left, v);
            case PaintKey::BorderRadius: return applyBorderRadius(node, v);
            case PaintKey::BorderTopLeftRadius: return applyCornerRadius(node, Corner::TopLeft, v);
            case PaintKey::BorderTopRightRadius: return applyCornerRadius(node, Corner::TopRight, v);
            case PaintKey::BorderBottomRightRadius: return applyCornerRadius(node, Corner::BottomRight, v);
            case PaintKey::BorderBottomLeftRadius: return applyCornerRadius(node, Corner::BottomLeft, v);
            case PaintKey::FontSize: return applyFontSize(node, v);
            case PaintKey::FontFamily: return applyFontFamily(node, v);
            case PaintKey::FontWeight: return applyFontWeight(node, v);
            case PaintKey::LetterSpacing: return applyLetterSpacing(node, v);
            case PaintKey::LineHeight: return applyLineHeight(node, v);
            case PaintKey::TextAlign: return applyTextAlign(node, v);
            case PaintKey::TextTransform: return applyTextTransform(node, v);
            case PaintKey::WhiteSpace: return applyWhiteSpace(node, v);
            case PaintKey::TextOverflow: return applyTextOverflow(node, v);
            case PaintKey::TextRuns: return applyTextRuns(node, v);
            case PaintKey::TextValue:
            case PaintKey::Text:
            case PaintKey::Value: return applyTextValue(node, v);
            case PaintKey::Placeholder: return applyPlaceholder(node, v);
            case PaintKey::CaretPos: return applyCaretPos(node, v);
            case PaintKey::Focused: return applyFocused(node, v);
            case PaintKey::Secure: return applySecure(node, v);
            case PaintKey::Multiline: return applyMultiline(node, v);
            case PaintKey::ImageAsset:
            case PaintKey::Src:
            case PaintKey::Asset: return applyImageAsset(node, v);
            case PaintKey::Uv: return applyUv(node, v);
            case PaintKey::Slices: return applySlices(node, v);
            case PaintKey::AssetSize: return applyAssetSize(node, v);
            case PaintKey::Markup: return applySvgMarkup(node, v);
            case PaintKey::Opacity: return applyOpacity(node, v);
            case PaintKey::MixBlendMode: return applyMixBlendMode(node, v);
            case PaintKey::Transform: return applyTransform(node, v);
            case PaintKey::BoxShadow: return applyBoxShadow(node, v);
            case PaintKey::TextShadow: return applyTextShadow(node, v);
            case PaintKey::Filter: return applyFilter(node, v);
            case PaintKey::ZIndex: return applyZIndex(node, v);
            case PaintKey::Cursor: return applyCursor(node, v);
            case PaintKey::PointerEvents: return applyPointerEvents(node, v);
            case PaintKey::Tint: return applyImageTint(node, v);
            case PaintKey::CaretColor: return applyCaretColor(node, v);
            case PaintKey::FontStyle: return applyFontStyle(node, v);
            case PaintKey::LineClamp: return applyLineClamp(node, v);
            case PaintKey::OverflowWrap: return applyOverflowWrap(node, v);
            case PaintKey::TabSize: return applyTabSize(node, v);
            case PaintKey::TextDecoration: return applyTextDecoration(node, v);
            case PaintKey::TextDecorationColor: return applyTextDecorationColor(node, v);
            case PaintKey::TextDecorationLine: return applyTextDecorationLine(node, v);
            case PaintKey::TextDecorationStyle: return applyTextDecorationStyle(node, v);
            case PaintKey::TextDecorationThickness: return applyTextDecorationThickness(node, v);
            case PaintKey::TextUnderlineOffset: return applyTextUnderlineOffset(node, v);
            case PaintKey::VerticalAlign: return applyVerticalAlign(node, v);
            case PaintKey::WordBreak: return applyWordBreak(node, v);
            case PaintKey::Hyphens: return applyHyphens(node, v);
            case PaintKey::TextAlignLast: return applyTextAlignLast(node, v);
            case PaintKey::TextIndent: return applyTextIndent(node, v);
            case PaintKey::WordSpacing: return applyWordSpacing(node, v);
            case PaintKey::AccentColor: return applyAccentColor(node, v);
            case PaintKey::BackdropFilter: return applyBackdropFilter(node, v);
            case PaintKey::Blur: return applyBlur(node, v);
            case PaintKey::BorderStyle: return applyBorderStyle(node, v);
            case PaintKey::BorderTopStyle: return applyBorderSideStyle(node, BorderSide::Top, v);
            case PaintKey::BorderRightStyle: return applyBorderSideStyle(node, BorderSide::Right, v);
            case PaintKey::BorderBottomStyle: return applyBorderSideStyle(node, BorderSide::Bottom, v);
            case PaintKey::BorderLeftStyle: return applyBorderSideStyle(node, BorderSide::Left, v);
            case PaintKey::ClipPath: return applyClipPath(node, v);
            case PaintKey::Isolation: return applyIsolation(node, v);
            case PaintKey::ObjectFit: return applyObjectFit(node, v);
            case PaintKey::ObjectPosition: return applyObjectPosition(node, v);
            case PaintKey::Outline: return applyOutline(node, v);
            case PaintKey::OutlineColor: return applyOutlineColor(node, v);
            case PaintKey::OutlineOffset: return applyOutlineOffset(node, v);
            case PaintKey::OutlineStyle: return applyOutlineStyle(node, v);
            case PaintKey::OutlineWidth: return applyOutlineWidth(node, v);
            case PaintKey::Visibility: return applyVisibility(node, v);
            case PaintKey::Rotate: return applyRotate(node, v);
            case PaintKey::Scale: return applyScale(node, v);
            case PaintKey::TransformOrigin: return applyTransformOrigin(node, v);
            case PaintKey::Translate: return applyTranslate(node, v);
            case PaintKey::OverscrollBehavior: return applyOverscrollBehavior(node, v);
            case PaintKey::OverscrollBehaviorX: return applyOverscrollBehaviorX(node, v);
            case PaintKey::OverscrollBehaviorY: return applyOverscrollBehaviorY(node, v);
            case PaintKey::ScrollBehavior: return applyScrollBehavior(node, v);
            case PaintKey::ScrollbarColor: return applyScrollbarColor(node, v);
            case PaintKey::ScrollbarGutter: return applyScrollbarGutter(node, v);
            case PaintKey::ScrollbarWidth: return applyScrollbarWidth(node, v);
            case PaintKey::ScrollY: return applyScrollY(node, v);
            case PaintKey::TouchAction: return applyTouchAction(node, v);
            case PaintKey::UserSelect: return applyUserSelect(node, v);
            case PaintKey::Appearance:
            case PaintKey::WillChange: return;
            case PaintKey::Unknown:
            case PaintKey::Count: return;
        }
    }
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#elif defined(_MSC_VER)
#pragma warning(pop)
#endif

    void applyPaintKey(PrimitiveNode *node, std::string_view key, const PropValue &v) {
        applyPaintKey(node, lookupPaintKey(key), v);
    }
}
