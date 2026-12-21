#include "layout/paint/paint_text_values.h"

#include "core/ascii.h"
#include "layout/inheritance.h"
#include "render/style/css_number.h"
#include "render/style/css_parts.h"

namespace creact {
    namespace {
        std::optional<TextLengthUnit> lengthUnitOf(std::string_view unit) {
            if (unit.empty()) return TextLengthUnit::None;

            if (unit == "%") return TextLengthUnit::Percent;

            if (cssIEquals(unit, "px")) return TextLengthUnit::Px;

            if (cssIEquals(unit, "em")) return TextLengthUnit::Em;

            return std::nullopt;
        }
    }

    bool propIs(const PropValue &v, const char *keyword) {
        const auto *s = std::get_if<std::string>(&v);

        return s && cssIs(*s, keyword);
    }

    std::optional<TextLength> textLengthOfWord(std::string_view word) {
        const std::string text(trimAscii(word));
        const char *unitStart = nullptr;
        TextLength length;
        if (!parseFloatPrefix(text.c_str(), &unitStart, &length.value)) return std::nullopt;

        const auto unit = lengthUnitOf(unitStart);
        if (!unit) return std::nullopt;

        length.unit = *unit;

        return length;
    }

    std::optional<TextLength> textLengthOf(const PropValue &v) {
        if (const auto *d = std::get_if<double>(&v)) return TextLength{clampToFloat(*d)};

        const auto *s = std::get_if<std::string>(&v);

        return s ? textLengthOfWord(*s) : std::nullopt;
    }

    void setPaintBit(PrimitiveNode *node, PaintBits bit, bool on) {
        if (on) orExplicitMask(node, bit);
        else clearExplicitMask(node, bit);
    }

    void setTextBit(PrimitiveNode *node, TextBits bit, bool on) {
        if (on) node->paint.text.explicitMask |= bit;
        else node->paint.text.explicitMask &= ~bit;
    }
}
