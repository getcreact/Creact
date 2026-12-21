#ifndef CREACT_TEXT_EDIT_FIELD_PROPS_H
#define CREACT_TEXT_EDIT_FIELD_PROPS_H

#include "core/ascii.h"
#include "core/strtod.h"
#include "render/primitive_node.h"

#include <cmath>
#include <optional>
#include <string>
#include <string_view>

namespace creact::text_edit {
    inline const std::string *stringProp(const PrimitiveNode &node, const char *key) {
        const PropValue *v = node.props.find(key);

        return v ? std::get_if<std::string>(v) : nullptr;
    }

    inline bool keywordEquals(std::string_view value, std::string_view keyword) {
        return asciiIEquals(value, keyword);
    }

    inline bool propIs(const PrimitiveNode &node, const char *key, std::string_view want) {
        const std::string *s = stringProp(node, key);

        return s && keywordEquals(*s, want);
    }

    inline bool boolProp(const PrimitiveNode &node, const char *key) {
        const PropValue *v = node.props.find(key);
        if (!v) return false;

        if (const bool *b = std::get_if<bool>(v)) return *b;

        const std::string *s = std::get_if<std::string>(v);

        return s && *s != "false";
    }

    inline std::optional<double> numberFromText(const std::string &s) {
        const char *end = s.data() + s.size();
        if (s.empty() || numberSpanEnd(s.data(), end, true) != end) return std::nullopt;

        return parseDecimal(s.c_str(), nullptr);
    }

    inline std::optional<double> numberValue(const PropValue &v) {
        if (const double *n = std::get_if<double>(&v)) return *n;

        if (const std::string *s = std::get_if<std::string>(&v)) return numberFromText(*s);

        return std::nullopt;
    }

    inline std::optional<double> numberProp(const PrimitiveNode &node, const char *key) {
        const PropValue *v = node.props.find(key);
        if (!v) return std::nullopt;

        const std::optional<double> d = numberValue(*v);

        return d && std::isfinite(*d) ? d : std::nullopt;
    }
}

#endif
