#include "render/style/animation/animatable_prop.h"

#include "core/ascii.h"
#include "render/style/css_scan.h"

#include <initializer_list>
#include <iterator>
#include <optional>
#include <span>
#include <string>
#include <string_view>

namespace creact {
    namespace {
        using P = AnimatableProp;

        struct PropInfo {
            const char *css;
            const char *key;
            bool layout;
            bool inherited;
        };

        constexpr PropInfo kProps[] = {
            {"opacity", "opacity", false, false},
            {"transform", "transform", false, false},
            {"translate", "translate", false, false},
            {"rotate", "rotate", false, false},
            {"scale", "scale", false, false},
            {"transform-origin", "transformOrigin", false, false},
            {"color", "color", false, true},
            {"background-color", "backgroundColor", false, false},
            {"border-color", "borderColor", false, false},
            {"border-top-color", "borderTopColor", false, false},
            {"border-right-color", "borderRightColor", false, false},
            {"border-bottom-color", "borderBottomColor", false, false},
            {"border-left-color", "borderLeftColor", false, false},
            {"border-radius", "borderRadius", false, false},
            {"box-shadow", "boxShadow", false, false},
            {"text-shadow", "textShadow", false, true},
            {"border-width", "borderWidth", true, false},
            {"border-top-width", "borderTopWidth", true, false},
            {"border-right-width", "borderRightWidth", true, false},
            {"border-bottom-width", "borderBottomWidth", true, false},
            {"border-left-width", "borderLeftWidth", true, false},
            {"width", "width", true, false},
            {"height", "height", true, false},
            {"min-width", "minWidth", true, false},
            {"min-height", "minHeight", true, false},
            {"max-width", "maxWidth", true, false},
            {"max-height", "maxHeight", true, false},
            {"top", "top", true, false},
            {"right", "right", true, false},
            {"bottom", "bottom", true, false},
            {"left", "left", true, false},
            {"margin-top", "marginTop", true, false},
            {"margin-right", "marginRight", true, false},
            {"margin-bottom", "marginBottom", true, false},
            {"margin-left", "marginLeft", true, false},
            {"padding-top", "paddingTop", true, false},
            {"padding-right", "paddingRight", true, false},
            {"padding-bottom", "paddingBottom", true, false},
            {"padding-left", "paddingLeft", true, false},
            {"row-gap", "rowGap", true, false},
            {"column-gap", "columnGap", true, false},
            {"flex-basis", "flexBasis", true, false},
            {"flex-grow", "flexGrow", true, false},
            {"flex-shrink", "flexShrink", true, false},
        };

        static_assert(std::size(kProps) == kAnimatablePropCount, "kProps must match AnimatableProp");

        const PropInfo &infoOf(AnimatableProp prop) {
            return kProps[animatablePropIndex(prop)];
        }

        struct Group {
            const char *css;
            std::initializer_list<P> props;
        };

        const Group kGroups[] = {
            {"background", {P::BackgroundColor}},
            {"border-color",
             {P::BorderColor, P::BorderTopColor, P::BorderRightColor, P::BorderBottomColor, P::BorderLeftColor}},
            {"border-width",
             {P::BorderWidth, P::BorderTopWidth, P::BorderRightWidth, P::BorderBottomWidth, P::BorderLeftWidth}},
            {"border",
             {P::BorderColor, P::BorderTopColor, P::BorderRightColor, P::BorderBottomColor, P::BorderLeftColor,
              P::BorderWidth, P::BorderTopWidth, P::BorderRightWidth, P::BorderBottomWidth, P::BorderLeftWidth}},
            {"border-top", {P::BorderTopColor, P::BorderTopWidth}},
            {"border-right", {P::BorderRightColor, P::BorderRightWidth}},
            {"border-bottom", {P::BorderBottomColor, P::BorderBottomWidth}},
            {"border-left", {P::BorderLeftColor, P::BorderLeftWidth}},
            {"border-top-left-radius", {P::BorderRadius}},
            {"border-top-right-radius", {P::BorderRadius}},
            {"border-bottom-right-radius", {P::BorderRadius}},
            {"border-bottom-left-radius", {P::BorderRadius}},
            {"inset", {P::Top, P::Right, P::Bottom, P::Left}},
            {"margin", {P::MarginTop, P::MarginRight, P::MarginBottom, P::MarginLeft}},
            {"padding", {P::PaddingTop, P::PaddingRight, P::PaddingBottom, P::PaddingLeft}},
            {"gap", {P::RowGap, P::ColumnGap}},
            {"grid-gap", {P::RowGap, P::ColumnGap}},
            {"flex", {P::FlexBasis, P::FlexGrow, P::FlexShrink}},
        };

        constexpr const char *kBorderColorLonghands[] = {
            "border-top-color", "border-right-color", "border-bottom-color", "border-left-color"
        };
        constexpr const char *kBorderRadiusLonghands[] = {
            "border-top-left-radius", "border-top-right-radius", "border-bottom-right-radius",
            "border-bottom-left-radius"
        };
        constexpr const char *kBorderWidthLonghands[] = {
            "border-top-width", "border-right-width", "border-bottom-width", "border-left-width"
        };

        bool startsCamelCaseWord(std::string_view s, size_t i) {
            return i > 0 && s[i] >= 'A' && s[i] <= 'Z' && s[i - 1] >= 'a' && s[i - 1] <= 'z';
        }

        std::string kebabName(std::string_view s) {
            std::string out;
            out.reserve(s.size() + 4);
            for (size_t i = 0; i < s.size(); ++i) {
                if (startsCamelCaseWord(s, i)) out.push_back('-');
                out.push_back(asciiLower(s[i]));
            }

            return out;
        }
    }

    bool isLayoutProp(AnimatableProp prop) {
        return infoOf(prop).layout;
    }

    bool isInheritedProp(AnimatableProp prop) {
        return infoOf(prop).inherited;
    }

    std::span<const char *const> transitionEventNames(AnimatableProp prop) {
        switch (prop) {
            case P::BorderColor: return kBorderColorLonghands;
            case P::BorderRadius: return kBorderRadiusLonghands;
            case P::BorderWidth: return kBorderWidthLonghands;
            default: return {&infoOf(prop).css, 1};
        }
    }

    const char *animatablePropKey(AnimatableProp prop) {
        return infoOf(prop).key;
    }

    std::optional<AnimatableProp> animatablePropForKey(std::string_view key) {
        for (size_t i = 0; i < kAnimatablePropCount; ++i) {
            if (cssIEquals(key, kProps[i].key)) return animatablePropAt(i);
        }

        if (cssIEquals(key, "background")) return P::BackgroundColor;

        return std::nullopt;
    }

    AnimatablePropSet animatablePropSet(std::initializer_list<AnimatableProp> props) {
        AnimatablePropSet set;
        for (AnimatableProp prop: props) set.set(animatablePropIndex(prop));

        return set;
    }

    AnimatablePropSet resolveTransitionProperty(std::string_view name) {
        if (name.empty() || name.starts_with("--")) return {};

        const std::string kebab = kebabName(name);
        for (const Group &g: kGroups) {
            if (kebab == g.css) return animatablePropSet(g.props);
        }

        for (size_t i = 0; i < kAnimatablePropCount; ++i) {
            if (kebab == kProps[i].css) return AnimatablePropSet().set(i);
        }

        return {};
    }
}
