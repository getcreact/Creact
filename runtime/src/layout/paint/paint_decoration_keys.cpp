#include "layout/paint/paint_handlers.h"

#include "layout/paint/paint_text_values.h"
#include "layout/paint/paint_values.h"
#include "render/style/css_number.h"
#include "render/style/css_parts.h"

#include <optional>
#include <string>
#include <string_view>

namespace creact {
    namespace {
        constexpr CssKeyword<DecorationStyle> kDecorationStyles[] = {
            {"solid", DecorationStyle::Solid},
            {"double", DecorationStyle::Double},
            {"dotted", DecorationStyle::Dotted},
            {"dashed", DecorationStyle::Dashed},
            {"wavy", DecorationStyle::Wavy}
        };

        DecorationLength decorationLengthFrom(const TextLength &length) {
            if (length.unit == TextLengthUnit::Percent)
                return DecorationLength{DecorationLength::Kind::Percent, length.value};

            if (length.unit == TextLengthUnit::Em)
                return DecorationLength{DecorationLength::Kind::Percent, length.value * 100.0f};

            return DecorationLength{DecorationLength::Kind::Px, length.value};
        }

        std::optional<DecorationLength> decorationLengthOfWord(std::string_view word) {
            if (cssIs(word, "auto")) return DecorationLength{DecorationLength::Kind::Auto, 0.0f};

            if (cssIs(word, "from-font")) return DecorationLength{DecorationLength::Kind::FromFont, 0.0f};

            const auto length = textLengthOfWord(word);
            if (!length) return std::nullopt;

            return decorationLengthFrom(*length);
        }

        std::optional<DecorationLength> decorationLengthOf(const PropValue &v) {
            if (const auto *d = std::get_if<double>(&v))
                return DecorationLength{DecorationLength::Kind::Px, clampToFloat(*d)};

            const auto *s = std::get_if<std::string>(&v);

            return s ? decorationLengthOfWord(*s) : std::nullopt;
        }

        bool addDecorationLine(std::string_view word, DecorationLines &lines) {
            if (cssIs(word, "underline")) lines |= DecorationLines::Underline;
            else if (cssIs(word, "overline")) lines |= DecorationLines::Overline;
            else if (cssIs(word, "line-through")) lines |= DecorationLines::LineThrough;
            else if (cssIs(word, "none")) lines = DecorationLines::None;
            else return cssIs(word, "blink") || cssIs(word, "spelling-error") || cssIs(word, "grammar-error");

            return true;
        }

        std::optional<DecorationLines> decorationLinesOf(const PropValue &v) {
            const auto *s = std::get_if<std::string>(&v);
            if (!s) return std::nullopt;

            DecorationLines lines = DecorationLines::None;
            for (const std::string_view word: cssSplitTop(*s)) {
                if (!addDecorationLine(word, lines)) return std::nullopt;
            }

            return lines;
        }

        bool applyDecorationColorWord(std::string_view word, TextDecorationSpec &spec) {
            const std::optional<Color> c = Color::parseCSS(word);
            if (!c) return false;

            spec.colorSet = true;
            spec.color = *c;

            return true;
        }

        bool applyDecorationWord(std::string_view word, TextDecorationSpec &spec) {
            if (addDecorationLine(word, spec.lines)) return true;

            if (const auto style = cssKeyword<DecorationStyle>(word, kDecorationStyles)) {
                spec.style = *style;

                return true;
            }

            if (cssIs(word, "currentcolor")) {
                spec.colorSet = false;

                return true;
            }

            if (const auto thickness = decorationLengthOfWord(word)) {
                spec.thickness = *thickness;

                return true;
            }

            return applyDecorationColorWord(word, spec);
        }

        std::optional<TextDecorationSpec> decorationSpecOf(const PropValue &v) {
            const auto *s = std::get_if<std::string>(&v);
            if (!s) return std::nullopt;

            TextDecorationSpec spec;
            for (const std::string_view word: cssSplitTop(*s)) {
                if (!applyDecorationWord(word, spec)) return std::nullopt;
            }

            return spec;
        }
    }

    void applyTextDecoration(PrimitiveNode *node, const PropValue &v) {
        const auto spec = reportedIfInvalid("textDecoration", v, decorationSpecOf(v));
        node->paint.text.decoration = spec.value_or(TextDecorationSpec{});
    }

    void applyTextDecorationLine(PrimitiveNode *node, const PropValue &v) {
        const auto lines = reportedIfInvalid("textDecorationLine", v, decorationLinesOf(v));
        node->paint.text.decoration.lines = lines.value_or(DecorationLines::None);
    }

    void applyTextDecorationStyle(PrimitiveNode *node, const PropValue &v) {
        const auto style = reportedIfInvalid("textDecorationStyle", v,
                                             propKeyword<DecorationStyle>(v, kDecorationStyles));
        node->paint.text.decoration.style = style.value_or(DecorationStyle::Solid);
    }

    void applyTextDecorationColor(PrimitiveNode *node, const PropValue &v) {
        const bool current = isReset(v) || propIs(v, "currentcolor");
        const auto color = current ? std::nullopt : reportedIfInvalid("textDecorationColor", v, colorOf(v));
        TextDecorationSpec &d = node->paint.text.decoration;
        d.colorSet = color.has_value();
        if (color) d.color = *color;
    }

    void applyTextDecorationThickness(PrimitiveNode *node, const PropValue &v) {
        const auto thickness = reportedIfInvalid("textDecorationThickness", v, decorationLengthOf(v));
        node->paint.text.decoration.thickness = thickness.value_or(DecorationLength{});
    }

    void applyTextUnderlineOffset(PrimitiveNode *node, const PropValue &v) {
        const auto offset = reportedIfInvalid("textUnderlineOffset", v, decorationLengthOf(v));
        node->paint.text.underlineOffset = offset.value_or(DecorationLength{});
        setTextBit(node, TextBits::UnderlineOffset, offset.has_value());
    }
}
