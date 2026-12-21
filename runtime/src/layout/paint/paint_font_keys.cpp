#include "layout/paint/paint_handlers.h"

#include "layout/inheritance.h"
#include "layout/paint/paint_bits.h"
#include "layout/paint/paint_text_values.h"
#include "layout/paint/paint_values.h"
#include "render/style/css_number.h"
#include "render/style/css_parts.h"

#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace creact {
    namespace {
        constexpr int kLighterPlaceholderWeight = 100;

        constexpr CssKeyword<int8_t> kRelativeWeights[] = {{"bolder", int8_t(1)}, {"lighter", int8_t(-1)}};

        constexpr CssKeyword<FontSlant> kFontStyles[] = {
            {"normal", FontSlant::Normal}, {"italic", FontSlant::Italic}, {"oblique", FontSlant::Oblique}
        };

        std::optional<float> letterSpacingOf(const PropValue &v) {
            if (const auto *d = std::get_if<double>(&v)) return clampToFloat(*d);

            const auto *s = std::get_if<std::string>(&v);
            if (!s) return std::nullopt;

            if (cssIs(*s, "normal")) return 0.0f;

            const char *next = nullptr;
            float f = 0.0f;
            if (!parseFloatPrefix(s->c_str(), &next, &f)) return std::nullopt;

            return f;
        }

        std::optional<LengthPercentage> fontSizeSpecOf(const PropValue &v) {
            if (const auto *d = std::get_if<double>(&v)) return LengthPercentage{0.0f, clampToFloat(*d)};

            const auto *s = std::get_if<std::string>(&v);

            return s ? parseLengthPercentage(*s) : std::nullopt;
        }

        int relativePlaceholderWeight(int8_t relative) {
            return relative > 0 ? kFontWeightBold : kLighterPlaceholderWeight;
        }

        std::optional<FontSlant> fontStyleOf(const PropValue &v) {
            const auto *s = std::get_if<std::string>(&v);
            if (!s) return std::nullopt;

            const std::vector<std::string_view> words = cssSplitTop(*s);
            if (words.size() == 1) return cssKeyword<FontSlant>(words[0], kFontStyles);

            const bool obliqueAngle = words.size() == 2 && cssIs(words[0], "oblique") && cssAngle(words[1]);
            if (!obliqueAngle) return std::nullopt;

            return FontSlant::Oblique;
        }
    }

    void applyFontSize(PrimitiveNode *node, const PropValue &v) {
        auto &p = node->paint;
        const std::optional<LengthPercentage> spec = isReset(v) ? std::nullopt : fontSizeSpecOf(v);
        if (spec) {
            p.fontSizeSpec = *spec;
            p.fontSize = fontSizeFrom(p.fontSizeSpec, kDefaultFontSize);
            orExplicitMask(node, PaintBits::FontSize);

            return;
        }

        if (!isReset(v)) warnRejectedValue("fontSize", v);

        p.fontSizeSpec = LengthPercentage{0.0f, kDefaultFontSize};
        p.fontSize = kDefaultFontSize;
        clearExplicitMask(node, PaintBits::FontSize);
    }

    void applyFontFamily(PrimitiveNode *node, const PropValue &v) {
        if (const auto *s = std::get_if<std::string>(&v)) {
            node->paint.fontFamily = *s;
            orExplicitMask(node, PaintBits::FontFamily);
        } else if (isReset(v)) {
            node->paint.fontFamily.clear();
            clearExplicitMask(node, PaintBits::FontFamily);
        }
    }

    void applyFontWeight(PrimitiveNode *node, const PropValue &v) {
        const auto relative = propKeyword<int8_t>(v, kRelativeWeights);
        const auto absolute = relative ? std::nullopt : parseFontWeight(v);
        if (!relative && !absolute && !isReset(v)) {
            warnRejectedValue("fontWeight", v);

            return;
        }

        node->paint.text.fontWeightRelative = relative.value_or(int8_t(0));
        node->paint.fontWeight = relative ? relativePlaceholderWeight(*relative)
                                          : absolute.value_or(kDefaultFontWeight);
        setPaintBit(node, PaintBits::FontWeight, relative || absolute);
    }

    void applyFontStyle(PrimitiveNode *node, const PropValue &v) {
        const auto style = reportedIfInvalid("fontStyle", v, fontStyleOf(v));
        node->paint.text.fontStyle = style.value_or(FontSlant::Normal);
        setTextBit(node, TextBits::FontStyle, style.has_value());
    }

    void applyLetterSpacing(PrimitiveNode *node, const PropValue &v) {
        if (isReset(v)) {
            node->paint.letterSpacing = 0.0f;
            clearExplicitMask(node, PaintBits::LetterSpacing);

            return;
        }

        node->paint.letterSpacing = reportedIfInvalid("letterSpacing", v, letterSpacingOf(v)).value_or(0.0f);
        orExplicitMask(node, PaintBits::LetterSpacing);
    }

    void applyLineHeight(PrimitiveNode *node, const PropValue &v) {
        auto &p = node->paint;
        if (isReset(v)) {
            p.lineHeightUnit = LineHeightUnit::Normal;
            p.lineHeightValue = 0.0f;
            clearExplicitMask(node, PaintBits::LineHeight);

            return;
        }

        if (const auto *d = std::get_if<double>(&v)) {
            p.lineHeightUnit = LineHeightUnit::Multiplier;
            p.lineHeightValue = clampToFloat(*d);
        } else if (const auto *s = std::get_if<std::string>(&v)) {
            const LineHeightValue lineHeight = parseLineHeight(*s).value_or(LineHeightValue{});
            p.lineHeightUnit = lineHeight.unit;
            p.lineHeightValue = lineHeight.value;
        }

        orExplicitMask(node, PaintBits::LineHeight);
    }
}
