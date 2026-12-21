#ifndef CREACT_TESTS_UNIT_GLYPH_ATLAS_BUILDERS_H
#define CREACT_TESTS_UNIT_GLYPH_ATLAS_BUILDERS_H

#include "render/backend/text/glyph.h"
#include "render/backend/text/glyph_atlas_store.h"
#include "render/backend/text/glyph_key.h"

#include <cstdint>
#include <optional>

namespace creact::test {
    inline creact::GlyphKey syntheticKey(uint32_t cp) {
        creact::GlyphKey key;
        key.sizeBucket = 16;
        key.glyph = int(cp);

        return key;
    }

    inline creact::Glyph syntheticGlyph(int w, int h) {
        creact::Glyph glyph;
        glyph.valid = true;
        glyph.w = w;
        glyph.h = h;

        return glyph;
    }

    inline bool placeSynthetic(creact::GlyphAtlasStore &store, uint32_t cp, int w, int h) {
        const std::optional<creact::AtlasRect> slot = store.reserve(w, h);
        if (!slot) return false;

        store.place(syntheticKey(cp), syntheticGlyph(w, h), *slot);

        return true;
    }

    inline uint32_t fillUntilOverflow(creact::GlyphAtlasStore &store, uint32_t cp, int side) {
        while (placeSynthetic(store, cp, side, side)) ++cp;

        return cp;
    }

    inline void growToMax(creact::GlyphAtlasStore &store) {
        while (store.canGrow()) {
            store.reserve(store.page().size, store.page().size);
            store.beginFrame();
        }
    }
}

#endif
