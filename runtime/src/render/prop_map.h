#ifndef CREACT_RENDER_PROP_MAP_H
#define CREACT_RENDER_PROP_MAP_H

#include "render/style/color.h"

#include <cstddef>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace creact {
    using PropValue = std::variant<std::monostate, bool, double, std::string, Color>;

    bool isColorKey(std::string_view key);

    struct PropMap {
        std::vector<std::pair<std::string, PropValue>> entries;

        const PropValue *find(std::string_view key) const;

        void set(std::string key, PropValue value);

        void erase(std::string_view key);

        void clear() { entries.clear(); }

        size_t size() const { return entries.size(); }
    };
}

#endif
