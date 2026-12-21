#ifndef CREACT_RENDER_BACKEND_TEXT_GLYPH_SEARCH_H
#define CREACT_RENDER_BACKEND_TEXT_GLYPH_SEARCH_H

#include "render/backend/text/font_face.h"
#include "render/backend/text/font_families.h"
#include "render/backend/text/glyph_hit.h"

#include <cstdint>
#include <optional>
#include <span>

namespace creact {
    enum class GlyphPresentation : uint8_t;

    class GlyphSearch {
    public:
        static GlyphSearch of(uint32_t presented);

        uint32_t codepoint() const { return cp_; }

        std::optional<GlyphHit> inked(const std::optional<GlyphHit> &hit);

        std::optional<GlyphHit> fallback() const { return otherPresentation_ ? otherPresentation_ : blank_; }

    private:
        GlyphSearch(uint32_t cp, GlyphPresentation presentation) : cp_(cp), presentation_(presentation) {}

        bool drawsInk(const GlyphHit &hit) const;

        bool presents(const GlyphHit &hit) const;

        uint32_t cp_;
        GlyphPresentation presentation_;
        std::optional<GlyphHit> blank_;
        std::optional<GlyphHit> otherPresentation_;
    };

    std::optional<GlyphHit> glyphInFace(const FontFace *face, uint32_t cp);

    std::optional<GlyphHit> glyphInEntry(const StackEntry &entry, uint32_t cp);

    std::optional<GlyphHit> inkedGlyphIn(std::span<const StackEntry> entries, GlyphSearch &search);
}

#endif
