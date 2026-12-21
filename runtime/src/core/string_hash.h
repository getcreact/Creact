#ifndef CREACT_CORE_STRING_HASH_H
#define CREACT_CORE_STRING_HASH_H

#include <cstddef>
#include <functional>
#include <string_view>

namespace creact {
    struct StringHash {
        using is_transparent = void;

        size_t operator()(std::string_view text) const { return std::hash<std::string_view>{}(text); }
    };
}

#endif
