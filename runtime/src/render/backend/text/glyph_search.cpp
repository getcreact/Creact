#include "render/backend/text/glyph_search.h"

#include "render/backend/text/blank_codepoints.h"
#include "render/backend/text/emoji_presentation.h"
#include "render/glyph_presentation.h"

namespace creact {
    namespace {
        bool drawsColor(const GlyphHit &hit) {
            return hit.face->artOf(hit.glyphIndex) != GlyphArt::Outline;
        }

        int glyphIndexIn(const FontFace *face, uint32_t cp) {
            return face && face->tables.drawsGlyphs() ? stbtt_FindGlyphIndex(&face->info, int(cp)) : 0;
        }
    }

    GlyphSearch GlyphSearch::of(uint32_t presented) {
        const uint32_t cp = codepointOf(presented);
        const GlyphPresentation asked = presentationOf(presented);
        const bool emojiByDefault = asked == GlyphPresentation::Default && defaultsToEmojiPresentation(cp);

        return GlyphSearch{cp, emojiByDefault ? GlyphPresentation::Emoji : asked};
    }

    std::optional<GlyphHit> GlyphSearch::inked(const std::optional<GlyphHit> &hit) {
        if (!hit) return hit;

        if (!drawsInk(*hit)) {
            if (!blank_) blank_ = hit;

            return std::nullopt;
        }

        if (presents(*hit)) return hit;

        if (!otherPresentation_) otherPresentation_ = hit;

        return std::nullopt;
    }

    bool GlyphSearch::drawsInk(const GlyphHit &hit) const {
        return rendersBlank(cp_) || !stbtt_IsGlyphEmpty(&hit.face->info, hit.glyphIndex) || drawsColor(hit);
    }

    bool GlyphSearch::presents(const GlyphHit &hit) const {
        if (presentation_ == GlyphPresentation::Default) return true;

        return drawsColor(hit) == (presentation_ == GlyphPresentation::Emoji);
    }

    std::optional<GlyphHit> glyphInFace(const FontFace *face, uint32_t cp) {
        const int index = glyphIndexIn(face, cp);
        if (!index) return std::nullopt;

        return GlyphHit{face, index, face->artOf(index) == GlyphArt::ColorImage};
    }

    std::optional<GlyphHit> glyphInEntry(const StackEntry &entry, uint32_t cp) {
        if (!unicodeRangeCovers(entry.ranges, cp)) return std::nullopt;

        return glyphInFace(entry.face, cp);
    }

    std::optional<GlyphHit> inkedGlyphIn(std::span<const StackEntry> entries, GlyphSearch &search) {
        for (const StackEntry &entry: entries) {
            if (const std::optional<GlyphHit> hit = search.inked(glyphInEntry(entry, search.codepoint()))) return hit;
        }

        return std::nullopt;
    }
}
