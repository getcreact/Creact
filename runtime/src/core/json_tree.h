#ifndef CREACT_CORE_JSON_TREE_H
#define CREACT_CORE_JSON_TREE_H

#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace creact {
    struct JsonField;

    struct JsonNode {
        enum class Kind { Other, Number, String, Array, Object };

        Kind kind = Kind::Other;
        double number = 0;
        std::string text;
        std::vector<JsonNode> items;
        std::vector<JsonField> fields;

        const JsonNode *field(std::string_view name) const;

        bool is(Kind k) const { return kind == k; }
    };

    struct JsonField {
        std::string name;
        JsonNode value;
    };

    std::optional<JsonNode> parseJsonTree(std::string_view json, std::string *error = nullptr);
}

#endif
