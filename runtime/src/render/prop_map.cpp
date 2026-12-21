#include "render/prop_map.h"

#include <algorithm>
#include <iterator>

namespace creact {
    bool isColorKey(std::string_view key) {
        constexpr std::string_view kColorKeys[] = {
            "background",  "backgroundColor", "backgroundImage",  "borderBottomColor",
            "borderColor", "borderLeftColor", "borderRightColor", "borderTopColor",
            "color",       "imageTint",       "placeholderColor", "selectionColor",
            "textColor",
        };

        return std::find(std::begin(kColorKeys), std::end(kColorKeys), key) != std::end(kColorKeys);
    }

    const PropValue *PropMap::find(std::string_view key) const {
        for (const auto &[k, v]: entries) {
            if (k == key) return &v;
        }

        return nullptr;
    }

    void PropMap::set(std::string key, PropValue value) {
        for (auto &[k, v]: entries) {
            if (k == key) {
                v = std::move(value);

                return;
            }
        }
        entries.emplace_back(std::move(key), std::move(value));
    }

    void PropMap::erase(std::string_view key) {
        entries.erase(std::remove_if(entries.begin(), entries.end(), [&](const auto &e) { return e.first == key; }),
                      entries.end());
    }
}
