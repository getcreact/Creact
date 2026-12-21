#include "layout/yoga/yoga_keywords.h"

#include "layout/yoga/layout_warn.h"

#include <span>
#include <string>
#include <string_view>

namespace creact {
    namespace {
        template<class E>
        struct KeywordValue {
            const char *name;
            E value;
        };

        constexpr KeywordValue<AlignMode> kAlignKeywords[] = {
            {"flex-start", AlignMode::Start},
            {"start", AlignMode::Start},
            {"center", AlignMode::Center},
            {"flex-end", AlignMode::End},
            {"end", AlignMode::End},
            {"stretch", AlignMode::Stretch},
            {"baseline", AlignMode::Baseline},
            {"space-between", AlignMode::SpaceBetween},
            {"space-around", AlignMode::SpaceAround},
            {"space-evenly", AlignMode::SpaceEvenly},
        };

        constexpr KeywordValue<JustifyMode> kJustifyKeywords[] = {
            {"flex-start", JustifyMode::Start},
            {"start", JustifyMode::Start},
            {"center", JustifyMode::Center},
            {"flex-end", JustifyMode::End},
            {"end", JustifyMode::End},
            {"space-between", JustifyMode::SpaceBetween},
            {"space-around", JustifyMode::SpaceAround},
            {"space-evenly", JustifyMode::SpaceEvenly},
        };

        constexpr KeywordValue<FlexDirectionMode> kFlexDirectionKeywords[] = {
            {"row", FlexDirectionMode::Row},
            {"row-reverse", FlexDirectionMode::RowReverse},
            {"column", FlexDirectionMode::Column},
            {"column-reverse", FlexDirectionMode::ColumnReverse},
        };

        constexpr KeywordValue<FlexWrapMode> kFlexWrapKeywords[] = {
            {"nowrap", FlexWrapMode::NoWrap},
            {"wrap", FlexWrapMode::Wrap},
            {"wrap-reverse", FlexWrapMode::WrapReverse},
        };

        template<class E>
        E keywordOrUnset(std::span<const KeywordValue<E>> table, std::string_view s) {
            for (const KeywordValue<E> &k: table) {
                if (s == k.name) return k.value;
            }

            return E::Unset;
        }

        std::string_view withoutOverflowSafety(std::string_view s) {
            for (const std::string_view prefix: {"safe ", "unsafe "}) {
                if (s.starts_with(prefix)) s.remove_prefix(prefix.size());
            }

            return s;
        }

        std::string_view normalizedAlign(std::string_view s) {
            s = withoutOverflowSafety(s);
            if (s == "first baseline" || s == "last baseline" || s == "last-baseline") return "baseline";

            if (s == "self-start") return "start";

            if (s == "self-end") return "end";

            return s;
        }

        std::string_view normalizedJustify(std::string_view s) {
            s = normalizedAlign(s);
            if (s == "left") return "start";

            if (s == "right") return "end";

            return s;
        }

        AlignMode alignValue(std::string_view k) {
            if (k == "normal" || k == "legacy" || k == "auto") return AlignMode::Unset;

            return keywordOrUnset<AlignMode>(kAlignKeywords, k);
        }

        void warnInvalidOverflow(std::string_view s) {
            const std::string value(s);
            const std::string message = "overflow: \"" + value + "\" is not a valid overflow value, using visible";
            warnLayoutOnce("overflow:" + value, message.c_str());
        }
    }

    AlignMode alignKeyword(std::string_view s) {
        return alignValue(normalizedAlign(s));
    }

    AlignMode justifySelfKeyword(std::string_view s) {
        return alignValue(normalizedJustify(s));
    }

    JustifyMode justifyKeyword(std::string_view s) {
        const std::string_view k = normalizedJustify(s);
        if (k == "normal" || k == "stretch") return JustifyMode::Unset;

        return keywordOrUnset<JustifyMode>(kJustifyKeywords, k);
    }

    FlexDirectionMode flexDirectionKeyword(std::string_view s) {
        return keywordOrUnset<FlexDirectionMode>(kFlexDirectionKeywords, s);
    }

    FlexWrapMode flexWrapKeyword(std::string_view s) {
        return keywordOrUnset<FlexWrapMode>(kFlexWrapKeywords, s);
    }

    YGFlexDirection yogaFlexDirection(FlexDirectionMode mode, YGFlexDirection fallback) {
        switch (mode) {
            case FlexDirectionMode::Row: return YGFlexDirectionRow;
            case FlexDirectionMode::RowReverse: return YGFlexDirectionRowReverse;
            case FlexDirectionMode::Column: return YGFlexDirectionColumn;
            case FlexDirectionMode::ColumnReverse: return YGFlexDirectionColumnReverse;
            case FlexDirectionMode::Unset: break;
        }

        return fallback;
    }

    YGWrap yogaWrap(FlexWrapMode mode, YGWrap fallback) {
        switch (mode) {
            case FlexWrapMode::NoWrap: return YGWrapNoWrap;
            case FlexWrapMode::Wrap: return YGWrapWrap;
            case FlexWrapMode::WrapReverse: return YGWrapWrapReverse;
            case FlexWrapMode::Unset: break;
        }

        return fallback;
    }

    YGJustify yogaJustify(JustifyMode mode, YGJustify fallback) {
        switch (mode) {
            case JustifyMode::Start: return YGJustifyFlexStart;
            case JustifyMode::Center: return YGJustifyCenter;
            case JustifyMode::End: return YGJustifyFlexEnd;
            case JustifyMode::SpaceBetween: return YGJustifySpaceBetween;
            case JustifyMode::SpaceAround: return YGJustifySpaceAround;
            case JustifyMode::SpaceEvenly: return YGJustifySpaceEvenly;
            case JustifyMode::Unset: break;
        }

        return fallback;
    }

    YGAlign yogaAlign(AlignMode mode, YGAlign fallback) {
        switch (mode) {
            case AlignMode::Start: return YGAlignFlexStart;
            case AlignMode::Center: return YGAlignCenter;
            case AlignMode::End: return YGAlignFlexEnd;
            case AlignMode::Stretch: return YGAlignStretch;
            case AlignMode::Baseline: return YGAlignBaseline;
            case AlignMode::SpaceBetween: return YGAlignSpaceBetween;
            case AlignMode::SpaceAround: return YGAlignSpaceAround;
            case AlignMode::SpaceEvenly: return YGAlignSpaceEvenly;
            case AlignMode::Unset: break;
        }

        return fallback;
    }

    OverflowMode parseOverflow(std::string_view s) {
        if (s == "hidden") return OverflowMode::Hidden;

        if (s == "scroll" || s == "auto" || s == "overlay") return OverflowMode::Scroll;

        if (s == "clip") return OverflowMode::Clip;

        if (s != "visible") warnInvalidOverflow(s);

        return OverflowMode::Visible;
    }
}
