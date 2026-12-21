#ifndef CREACT_RENDER_GLYPH_PRESENTATION_H
#define CREACT_RENDER_GLYPH_PRESENTATION_H

#include "render/text_layout_cache.h"

#include <cstdint>

namespace creact {
    enum class GlyphPresentation : uint8_t { Default, Text, Emoji };

    inline constexpr uint32_t kTextPresentationSelector = 0xFE0E;
    inline constexpr uint32_t kEmojiPresentationSelector = 0xFE0F;

    inline constexpr uint32_t kPresentationShift = 24;
    inline constexpr uint32_t kPresentedCodepointMask = (1u << kPresentationShift) - 1;

    constexpr uint32_t presentedCodepoint(uint32_t cp, GlyphPresentation presentation) {
        return cp | (uint32_t(presentation) << kPresentationShift);
    }

    constexpr uint32_t presentedCodepoint(uint32_t cp, CharFlags charFlags) {
        if (has(charFlags, CharFlags::EmojiPresentation)) return presentedCodepoint(cp, GlyphPresentation::Emoji);

        return has(charFlags, CharFlags::TextPresentation) ? presentedCodepoint(cp, GlyphPresentation::Text) : cp;
    }

    constexpr uint32_t codepointOf(uint32_t presented) {
        return presented & kPresentedCodepointMask;
    }

    constexpr GlyphPresentation presentationOf(uint32_t presented) {
        return static_cast<GlyphPresentation>(presented >> kPresentationShift);
    }

    constexpr CharFlags presentationFlagOf(uint32_t selector) {
        if (selector == kEmojiPresentationSelector) return CharFlags::EmojiPresentation;

        return selector == kTextPresentationSelector ? CharFlags::TextPresentation : CharFlags::None;
    }
}

#endif
