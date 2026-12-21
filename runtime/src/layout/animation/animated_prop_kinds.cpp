#include "layout/animation/animated_prop_kinds.h"

namespace creact {
    namespace {
        using P = AnimatableProp;
        using Paint = PrimitiveNode::Paint;
    }

    Color Paint::*paintColorOf(AnimatableProp prop) {
        switch (prop) {
            case P::TextColor: return &Paint::textColor;
            case P::BackgroundColor: return &Paint::background;
            case P::BorderColor: return &Paint::borderColor;
            case P::BorderTopColor: return &Paint::borderTopC;
            case P::BorderRightColor: return &Paint::borderRightC;
            case P::BorderBottomColor: return &Paint::borderBottomC;
            case P::BorderLeftColor: return &Paint::borderLeftC;
            default: return nullptr;
        }
    }

    bool isShadowProp(AnimatableProp prop) {
        return prop == P::BoxShadow || prop == P::TextShadow;
    }

    std::optional<BorderSide> borderSideOf(AnimatableProp prop) {
        switch (prop) {
            case P::BorderTopWidth: return BorderSide::Top;
            case P::BorderRightWidth: return BorderSide::Right;
            case P::BorderBottomWidth: return BorderSide::Bottom;
            case P::BorderLeftWidth: return BorderSide::Left;
            default: return std::nullopt;
        }
    }
}
