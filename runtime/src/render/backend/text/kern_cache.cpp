#include "render/backend/text/kern_cache.h"

#include "render/backend/text/font_face.h"

namespace creact {
    int KernCache::adjustment(const FontFace &face, int prev, int curr) {
        const Key key{&face, prev, curr};
        if (const auto hit = pairs_.find(key); hit != pairs_.end()) return hit->second;

        if (pairs_.size() >= kMaxPairs) pairs_.clear();

        const int advance = face.kerning.adjustment(prev, curr);
        pairs_.emplace(key, advance);

        return advance;
    }
}
