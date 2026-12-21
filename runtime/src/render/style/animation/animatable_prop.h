#ifndef CREACT_RENDER_STYLE_ANIMATION_ANIMATABLE_PROP_H
#define CREACT_RENDER_STYLE_ANIMATION_ANIMATABLE_PROP_H

#include <bitset>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <optional>
#include <span>
#include <string_view>

namespace creact {
    enum class AnimatableProp : uint8_t {
        Opacity,
        Transform,
        Translate,
        Rotate,
        Scale,
        TransformOrigin,
        TextColor,
        BackgroundColor,
        BorderColor,
        BorderTopColor,
        BorderRightColor,
        BorderBottomColor,
        BorderLeftColor,
        BorderRadius,
        BoxShadow,
        TextShadow,
        BorderWidth,
        BorderTopWidth,
        BorderRightWidth,
        BorderBottomWidth,
        BorderLeftWidth,
        Width,
        Height,
        MinWidth,
        MinHeight,
        MaxWidth,
        MaxHeight,
        Top,
        Right,
        Bottom,
        Left,
        MarginTop,
        MarginRight,
        MarginBottom,
        MarginLeft,
        PaddingTop,
        PaddingRight,
        PaddingBottom,
        PaddingLeft,
        RowGap,
        ColumnGap,
        FlexBasis,
        FlexGrow,
        FlexShrink,
        Count,
    };

    constexpr size_t kAnimatablePropCount = static_cast<size_t>(AnimatableProp::Count);

    using AnimatablePropSet = std::bitset<kAnimatablePropCount>;

    inline AnimatableProp animatablePropAt(size_t i) {
        return static_cast<AnimatableProp>(i);
    }

    inline size_t animatablePropIndex(AnimatableProp prop) {
        return static_cast<size_t>(prop);
    }

    AnimatablePropSet animatablePropSet(std::initializer_list<AnimatableProp> props);

    bool isLayoutProp(AnimatableProp prop);

    bool isInheritedProp(AnimatableProp prop);

    std::span<const char *const> transitionEventNames(AnimatableProp prop);

    const char *animatablePropKey(AnimatableProp prop);

    std::optional<AnimatableProp> animatablePropForKey(std::string_view key);

    AnimatablePropSet resolveTransitionProperty(std::string_view name);
}

#endif
