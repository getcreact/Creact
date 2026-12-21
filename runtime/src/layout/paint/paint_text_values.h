#ifndef CREACT_LAYOUT_PAINT_PAINT_TEXT_VALUES_H
#define CREACT_LAYOUT_PAINT_PAINT_TEXT_VALUES_H

#include "render/primitive_node.h"
#include "render/style/paint_effects.h"

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace creact {
    enum class TextLengthUnit : uint8_t { None, Px, Percent, Em };

    struct TextLength {
        float value = 0.0f;
        TextLengthUnit unit = TextLengthUnit::None;
    };

    bool propIs(const PropValue &v, const char *keyword);

    template<class T>
    std::optional<T> reportedIfInvalid(const char *key, const PropValue &v, std::optional<T> parsed) {
        const auto *s = std::get_if<std::string>(&v);
        if (!parsed && s) warnPaintValue(key, *s);

        return parsed;
    }

    std::optional<TextLength> textLengthOfWord(std::string_view word);

    std::optional<TextLength> textLengthOf(const PropValue &v);

    void setPaintBit(PrimitiveNode *node, PaintBits bit, bool on);

    void setTextBit(PrimitiveNode *node, TextBits bit, bool on);
}

#endif
