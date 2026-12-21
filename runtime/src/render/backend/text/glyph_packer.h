#ifndef CREACT_RENDER_BACKEND_TEXT_GLYPH_PACKER_H
#define CREACT_RENDER_BACKEND_TEXT_GLYPH_PACKER_H

#include "render/backend/text/glyph.h"
#include "render/backend/text/glyph_atlas_store.h"
#include "render/backend/text/glyph_key.h"

#include <cstdint>
#include <vector>

namespace creact {
    class GlyphPacker {
    public:
        GlyphPacker(GlyphAtlasStore &alpha, GlyphAtlasStore &color) : alpha_(alpha), color_(color) {}

        Glyph glyph(const GlyphKey &key);

    private:
        Glyph pack(const GlyphKey &key);

        Glyph packColor(const GlyphKey &key, Glyph metrics);

        template<class Draw>
        Glyph packInto(GlyphAtlasStore &store, const GlyphKey &key, const Glyph &metrics, Draw &&draw);

        GlyphAtlasStore &alpha_;
        GlyphAtlasStore &color_;
        std::vector<uint8_t> scratch_;
    };
}

#endif
