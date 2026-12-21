#ifndef CREACT_RENDER_STYLE_STYLE_TABLE_H
#define CREACT_RENDER_STYLE_STYLE_TABLE_H

#include "render/primitive_node.h"

#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace creact {
    struct StyleRule {
        PropMap props;
        int rank = 0;
        std::unordered_map<std::string, int> propRanks;
        std::vector<std::string> important;

        const PropValue *find(std::string_view key) const { return props.find(key); }

        int rankOf(const std::string &key) const;

        bool isImportant(const std::string &key) const;
    };

    class StyleTable {
    public:
        enum class State : uint8_t {
            Normal,
            Hover,
            Active,
            Focus,
        };

        StyleTable() = default;

        bool loadFromJSON(std::string_view json, std::string *error);

        const StyleRule *lookup(const char *className, State state) const;

        size_t size() const { return entries_.size(); }

        void clear() { entries_.clear(); }

    private:
        std::unordered_map<std::string, StyleRule> entries_;

        static std::string makeKey(const char *className, State state);
    };
}

#endif
