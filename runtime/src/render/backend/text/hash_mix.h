#ifndef CREACT_RENDER_BACKEND_TEXT_HASH_MIX_H
#define CREACT_RENDER_BACKEND_TEXT_HASH_MIX_H

#include <cstddef>
#include <functional>

namespace creact {
    template<typename T>
    size_t hashMix(size_t seed, const T &value) {
        return seed ^ (std::hash<T>()(value) + 0x9e3779b9u + (seed << 6) + (seed >> 2));
    }
}

#endif
