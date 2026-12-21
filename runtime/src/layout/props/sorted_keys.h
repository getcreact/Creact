#ifndef CREACT_LAYOUT_PROPS_SORTED_KEYS_H
#define CREACT_LAYOUT_PROPS_SORTED_KEYS_H

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <string_view>

namespace creact {
    template<class Entry, size_t N>
    constexpr bool namesAreSorted(const Entry (&entries)[N]) {
        for (size_t i = 1; i < N; ++i) {
            if (std::string_view(entries[i - 1].name) >= entries[i].name) return false;
        }

        return true;
    }

    template<class Entry, size_t N>
    const Entry *findByName(const Entry (&entries)[N], std::string_view name) {
        const auto nameOf = [](const Entry &e) { return std::string_view(e.name); };
        const Entry *it = std::ranges::lower_bound(entries, name, {}, nameOf);

        return it != std::end(entries) && nameOf(*it) == name ? it : nullptr;
    }
}

#endif
