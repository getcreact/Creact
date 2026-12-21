#include "layout/paint/paint_key.h"

#include "layout/props/sorted_keys.h"

#include <cstddef>
#include <string_view>

namespace creact {
    namespace {
        struct PaintKeyEntry {
            const char *name;
            PaintKey key;
        };

        constexpr PaintKeyEntry kPaintKeys[] = {
            {"accentColor", PaintKey::AccentColor},
            {"appearance", PaintKey::Appearance},
            {"asset", PaintKey::Asset},
            {"assetSize", PaintKey::AssetSize},
            {"backdropFilter", PaintKey::BackdropFilter},
            {"background", PaintKey::Background},
            {"backgroundColor", PaintKey::BackgroundColor},
            {"backgroundImage", PaintKey::BackgroundImage},
            {"blur", PaintKey::Blur},
            {"borderBottomColor", PaintKey::BorderBottomColor},
            {"borderBottomLeftRadius", PaintKey::BorderBottomLeftRadius},
            {"borderBottomRightRadius", PaintKey::BorderBottomRightRadius},
            {"borderBottomStyle", PaintKey::BorderBottomStyle},
            {"borderBottomWidth", PaintKey::BorderBottomWidth},
            {"borderColor", PaintKey::BorderColor},
            {"borderLeftColor", PaintKey::BorderLeftColor},
            {"borderLeftStyle", PaintKey::BorderLeftStyle},
            {"borderLeftWidth", PaintKey::BorderLeftWidth},
            {"borderRadius", PaintKey::BorderRadius},
            {"borderRightColor", PaintKey::BorderRightColor},
            {"borderRightStyle", PaintKey::BorderRightStyle},
            {"borderRightWidth", PaintKey::BorderRightWidth},
            {"borderStyle", PaintKey::BorderStyle},
            {"borderTopColor", PaintKey::BorderTopColor},
            {"borderTopLeftRadius", PaintKey::BorderTopLeftRadius},
            {"borderTopRightRadius", PaintKey::BorderTopRightRadius},
            {"borderTopStyle", PaintKey::BorderTopStyle},
            {"borderTopWidth", PaintKey::BorderTopWidth},
            {"borderWidth", PaintKey::BorderWidth},
            {"boxShadow", PaintKey::BoxShadow},
            {"caretColor", PaintKey::CaretColor},
            {"caretPos", PaintKey::CaretPos},
            {"clipPath", PaintKey::ClipPath},
            {"color", PaintKey::Color},
            {"cursor", PaintKey::Cursor},
            {"filter", PaintKey::Filter},
            {"focused", PaintKey::Focused},
            {"fontFamily", PaintKey::FontFamily},
            {"fontSize", PaintKey::FontSize},
            {"fontStyle", PaintKey::FontStyle},
            {"fontWeight", PaintKey::FontWeight},
            {"hyphens", PaintKey::Hyphens},
            {"imageAsset", PaintKey::ImageAsset},
            {"imageTint", PaintKey::ImageTint},
            {"isolation", PaintKey::Isolation},
            {"letterSpacing", PaintKey::LetterSpacing},
            {"lineClamp", PaintKey::LineClamp},
            {"lineHeight", PaintKey::LineHeight},
            {"markup", PaintKey::Markup},
            {"mixBlendMode", PaintKey::MixBlendMode},
            {"multiline", PaintKey::Multiline},
            {"objectFit", PaintKey::ObjectFit},
            {"objectPosition", PaintKey::ObjectPosition},
            {"opacity", PaintKey::Opacity},
            {"outline", PaintKey::Outline},
            {"outlineColor", PaintKey::OutlineColor},
            {"outlineOffset", PaintKey::OutlineOffset},
            {"outlineStyle", PaintKey::OutlineStyle},
            {"outlineWidth", PaintKey::OutlineWidth},
            {"overflowWrap", PaintKey::OverflowWrap},
            {"overscrollBehavior", PaintKey::OverscrollBehavior},
            {"overscrollBehaviorX", PaintKey::OverscrollBehaviorX},
            {"overscrollBehaviorY", PaintKey::OverscrollBehaviorY},
            {"placeholder", PaintKey::Placeholder},
            {"placeholderColor", PaintKey::PlaceholderColor},
            {"pointerEvents", PaintKey::PointerEvents},
            {"rotate", PaintKey::Rotate},
            {"scale", PaintKey::Scale},
            {"scrollBehavior", PaintKey::ScrollBehavior},
            {"scrollY", PaintKey::ScrollY},
            {"scrollbarColor", PaintKey::ScrollbarColor},
            {"scrollbarGutter", PaintKey::ScrollbarGutter},
            {"scrollbarWidth", PaintKey::ScrollbarWidth},
            {"secure", PaintKey::Secure},
            {"selectionColor", PaintKey::SelectionColor},
            {"slices", PaintKey::Slices},
            {"src", PaintKey::Src},
            {"tabSize", PaintKey::TabSize},
            {"text", PaintKey::Text},
            {"textAlign", PaintKey::TextAlign},
            {"textAlignLast", PaintKey::TextAlignLast},
            {"textColor", PaintKey::TextColor},
            {"textDecoration", PaintKey::TextDecoration},
            {"textDecorationColor", PaintKey::TextDecorationColor},
            {"textDecorationLine", PaintKey::TextDecorationLine},
            {"textDecorationStyle", PaintKey::TextDecorationStyle},
            {"textDecorationThickness", PaintKey::TextDecorationThickness},
            {"textIndent", PaintKey::TextIndent},
            {"textOverflow", PaintKey::TextOverflow},
            {"textRuns", PaintKey::TextRuns},
            {"textShadow", PaintKey::TextShadow},
            {"textTransform", PaintKey::TextTransform},
            {"textUnderlineOffset", PaintKey::TextUnderlineOffset},
            {"textValue", PaintKey::TextValue},
            {"tint", PaintKey::Tint},
            {"touchAction", PaintKey::TouchAction},
            {"transform", PaintKey::Transform},
            {"transformOrigin", PaintKey::TransformOrigin},
            {"translate", PaintKey::Translate},
            {"userSelect", PaintKey::UserSelect},
            {"uv", PaintKey::Uv},
            {"value", PaintKey::Value},
            {"verticalAlign", PaintKey::VerticalAlign},
            {"visibility", PaintKey::Visibility},
            {"whiteSpace", PaintKey::WhiteSpace},
            {"willChange", PaintKey::WillChange},
            {"wordBreak", PaintKey::WordBreak},
            {"wordSpacing", PaintKey::WordSpacing},
            {"zIndex", PaintKey::ZIndex},
        };

        constexpr size_t occurrences(PaintKey key) {
            size_t n = 0;
            for (const PaintKeyEntry &e: kPaintKeys) {
                if (e.key == key) ++n;
            }

            return n;
        }

        constexpr bool everyKeyAppearsOnce() {
            for (uint8_t k = 1; k < static_cast<uint8_t>(PaintKey::Count); ++k) {
                if (occurrences(static_cast<PaintKey>(k)) != 1) return false;
            }

            return occurrences(PaintKey::Unknown) == 0 && occurrences(PaintKey::Count) == 0;
        }

        static_assert(namesAreSorted(kPaintKeys), "kPaintKeys must be sorted by name");
        static_assert(everyKeyAppearsOnce(), "kPaintKeys must name every PaintKey exactly once");
    }

    PaintKey lookupPaintKey(std::string_view k) {
        const PaintKeyEntry *entry = findByName(kPaintKeys, k);

        return entry ? entry->key : PaintKey::Unknown;
    }

    bool isPaintKey(std::string_view k) {
        return lookupPaintKey(k) != PaintKey::Unknown;
    }
}
