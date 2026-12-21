#ifndef CREACT_INPUT_ROUTER_KEY_NAME_TABLE_H
#define CREACT_INPUT_ROUTER_KEY_NAME_TABLE_H

#include <optional>
#include <span>
#include <string_view>

namespace creact {
    struct NamePair {
        std::string_view from;
        std::string_view to;
    };

    inline std::optional<std::string_view> lookupName(std::span<const NamePair> table, std::string_view name) {
        for (const NamePair &p: table) {
            if (p.from == name) return p.to;
        }

        return std::nullopt;
    }

    inline std::string_view orEmpty(const char *name) {
        return name ? name : "";
    }
}

#endif
