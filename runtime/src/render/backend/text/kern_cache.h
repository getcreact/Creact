#ifndef CREACT_RENDER_BACKEND_TEXT_KERN_CACHE_H
#define CREACT_RENDER_BACKEND_TEXT_KERN_CACHE_H

#include "render/backend/text/hash_mix.h"

#include <cstddef>
#include <unordered_map>

namespace creact {
    struct FontFace;

    class KernCache {
    public:
        int adjustment(const FontFace &face, int prev, int curr);

    private:
        static constexpr size_t kMaxPairs = size_t(1) << 16;

        struct Key {
            const FontFace *face;
            int prev;
            int curr;

            bool operator==(const Key &o) const = default;
        };

        struct KeyHash {
            size_t operator()(const Key &k) const {
                return hashMix(hashMix(std::hash<const void *>()(k.face), k.prev), k.curr);
            }
        };

        std::unordered_map<Key, int, KeyHash> pairs_;
    };
}

#endif
