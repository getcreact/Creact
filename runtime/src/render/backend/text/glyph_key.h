#ifndef CREACT_RENDER_BACKEND_TEXT_GLYPH_KEY_H
#define CREACT_RENDER_BACKEND_TEXT_GLYPH_KEY_H

#include "render/backend/text/hash_mix.h"

#include <cstdint>

namespace creact {
    struct FontFace;

    struct GlyphKey {
        const FontFace *face = nullptr;
        int sizeBucket = 0;
        int glyph = 0;
        bool heavy = false;
        bool slanted = false;
        int phase = 0;

        bool operator==(const GlyphKey &o) const = default;
    };

    struct GlyphKeyHash {
        size_t operator()(const GlyphKey &k) const {
            size_t h = std::hash<const void *>()(k.face);
            h = hashMix(h, k.sizeBucket);
            h = hashMix(h, k.glyph);
            h = hashMix(h, k.heavy);
            h = hashMix(h, k.slanted);

            return hashMix(h, k.phase);
        }
    };
}

#endif
