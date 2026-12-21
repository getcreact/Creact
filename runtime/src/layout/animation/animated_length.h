#ifndef CREACT_LAYOUT_ANIMATION_ANIMATED_LENGTH_H
#define CREACT_LAYOUT_ANIMATION_ANIMATED_LENGTH_H

#include "render/style/animator.h"

#include <yoga/Yoga.h>

#include <cstdint>

namespace creact {
    enum class LengthSlot : uint8_t {
        None,
        Width,
        Height,
        MinWidth,
        MinHeight,
        MaxWidth,
        MaxHeight,
        Position,
        Margin,
        Padding,
        Gap,
        FlexBasis
    };

    struct LengthAccess {
        LengthSlot slot = LengthSlot::None;
        YGEdge edge = YGEdgeAll;
        YGGutter gutter = YGGutterAll;

        bool isLength() const { return slot != LengthSlot::None; }

        bool sharesShorthandSlot() const {
            return slot == LengthSlot::Position || slot == LengthSlot::Margin || slot == LengthSlot::Padding ||
                   slot == LengthSlot::Gap;
        }
    };

    LengthAccess lengthAccessOf(AnimatableProp prop);

    AnimatedValue readAnimatedLength(YGNodeConstRef y, const LengthAccess &access);

    void writeAnimatedLength(YGNodeRef y, const LengthAccess &access, const AnimatedValue &value);

    bool sameAnimatedLength(const LengthAccess &access, const AnimatedValue &a, const AnimatedValue &b);

    bool canInterpolateLength(const LengthAccess &access, const AnimatedValue &from, const AnimatedValue &to);

    AnimatedValue interpolateLength(const LengthAccess &access, const AnimatedValue &from, const AnimatedValue &to,
                                    float t);
}

#endif
