#ifndef CREACT_LAYOUT_PAINT_PAINT_VALUES_H
#define CREACT_LAYOUT_PAINT_PAINT_VALUES_H

#include "render/primitive_node.h"
#include "render/style/css_parts.h"

#include <optional>
#include <span>
#include <string>

namespace creact {
    inline bool isReset(const PropValue &v) {
        return std::holds_alternative<std::monostate>(v);
    }

    template<typename E>
    std::optional<E> propKeyword(const PropValue &v, std::span<const CssKeyword<E>> keywords) {
        const auto *s = std::get_if<std::string>(&v);

        return s ? cssKeyword(*s, keywords) : std::nullopt;
    }

    struct LineHeightValue {
        LineHeightUnit unit = LineHeightUnit::Normal;
        float value = 0.0f;
    };

    std::optional<Color> colorOf(const PropValue &v);

    int parseNumberList(const std::string &s, float (&out)[4]);

    int parseCornerList(const std::string &s, CornerRadius (&out)[4]);

    std::optional<int> parseFontWeight(const PropValue &v);

    std::optional<LineHeightValue> parseLineHeight(const std::string &s);

    void warnRejectedValue(const char *key, const PropValue &v);

    void setCurrentColorBit(PrimitiveNode::Paint &p, PrimitiveNode::Paint::CurrentColor bit, bool on);
}

#endif
