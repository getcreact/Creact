#include "layout/props/geometry_keys.h"

#include "layout/paint/paint_key.h"

namespace creact {
    namespace {
        bool isPaintOnly(PaintKey key) {
            switch (key) {
                case PaintKey::AccentColor:
                case PaintKey::Appearance:
                case PaintKey::Background:
                case PaintKey::BackgroundColor:
                case PaintKey::BackgroundImage:
                case PaintKey::BorderBottomColor:
                case PaintKey::BorderColor:
                case PaintKey::BorderLeftColor:
                case PaintKey::BorderRightColor:
                case PaintKey::BorderTopColor:
                case PaintKey::BoxShadow:
                case PaintKey::CaretColor:
                case PaintKey::ClipPath:
                case PaintKey::Color:
                case PaintKey::Cursor:
                case PaintKey::ImageTint:
                case PaintKey::Isolation:
                case PaintKey::MixBlendMode:
                case PaintKey::ObjectFit:
                case PaintKey::ObjectPosition:
                case PaintKey::Opacity:
                case PaintKey::Outline:
                case PaintKey::OutlineColor:
                case PaintKey::OutlineOffset:
                case PaintKey::OutlineStyle:
                case PaintKey::OutlineWidth:
                case PaintKey::OverscrollBehavior:
                case PaintKey::OverscrollBehaviorX:
                case PaintKey::OverscrollBehaviorY:
                case PaintKey::PlaceholderColor:
                case PaintKey::PointerEvents:
                case PaintKey::ScrollBehavior:
                case PaintKey::ScrollbarColor:
                case PaintKey::SelectionColor:
                case PaintKey::TextColor:
                case PaintKey::TextDecoration:
                case PaintKey::TextDecorationColor:
                case PaintKey::TextDecorationLine:
                case PaintKey::TextDecorationStyle:
                case PaintKey::TextDecorationThickness:
                case PaintKey::TextShadow:
                case PaintKey::TextUnderlineOffset:
                case PaintKey::Tint:
                case PaintKey::TouchAction:
                case PaintKey::TransformOrigin:
                case PaintKey::UserSelect:
                case PaintKey::Visibility:
                case PaintKey::WillChange:
                case PaintKey::ZIndex: return true;
                default: return false;
            }
        }

        bool mayFormContainingBlock(PaintKey key) {
            switch (key) {
                case PaintKey::BackdropFilter:
                case PaintKey::Blur:
                case PaintKey::Filter:
                case PaintKey::Rotate:
                case PaintKey::Scale:
                case PaintKey::Transform:
                case PaintKey::Translate: return true;
                default: return false;
            }
        }
    }

    bool changesGeometry(std::string_view key, bool hasOutOfFlowNodes) {
        const PaintKey paint = lookupPaintKey(key);
        if (mayFormContainingBlock(paint)) return hasOutOfFlowNodes;

        return !isPaintOnly(paint);
    }
}
