#ifndef CREACT_RENDER_TEXT_LAYOUT_CACHE_H
#define CREACT_RENDER_TEXT_LAYOUT_CACHE_H

#include "core/flags.h"
#include "render/text_params.h"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace creact {
    struct TextRunStyle {
        std::string family;
        float size = 16.0f;
        int weight = 400;
        FontSlant slant = FontSlant::Normal;
        float letterSpacing = 0.0f;
        float wordSpacing = 0.0f;
        TextTransformMode transform = TextTransformMode::None;
        LineHeightUnit lineHeightUnit = LineHeightUnit::Normal;
        float lineHeightValue = 0.0f;
        VerticalAlignSpec verticalAlign;
        uint16_t parent = 0;

        bool operator==(const TextRunStyle &) const = default;
    };

    struct TextRunSegment {
        uint32_t end = 0;
        uint16_t run = 0;

        bool operator==(const TextRunSegment &) const = default;
    };

    struct TextStyle {
        std::string family;
        float size = 16.0f;
        int weight = 400;
        float letterSpacing = 0.0f;
        float wordSpacing = 0.0f;
        float tabSize = 8.0f;
        float textIndent = 0.0f;
        int lineClamp = 0;
        FontSlant slant = FontSlant::Normal;
        WhiteSpaceMode whiteSpace = WhiteSpaceMode::Normal;
        TextTransformMode transform = TextTransformMode::None;
        WordBreakMode wordBreak = WordBreakMode::Normal;
        OverflowWrapMode overflowWrap = OverflowWrapMode::Normal;
        HyphensMode hyphens = HyphensMode::Manual;
        bool tabSizePx = false;
        bool textIndentPercent = false;
        bool ellipsis = false;
        bool plain = false;
        std::vector<TextRunStyle> runs;
        std::vector<TextRunSegment> segments;

        bool operator==(const TextStyle &) const = default;
    };

    enum class CharFlags : uint16_t {
        None = 0,
        Space = 1u << 0,
        Tab = 1u << 1,
        Newline = 1u << 2,
        SoftHyphen = 1u << 3,
        Hidden = 1u << 4,
        BreakAfter = 1u << 5,
        Cluster = 1u << 6,
        Cjk = 1u << 7,
        WordSeparator = 1u << 8,
        TextPresentation = 1u << 9,
        EmojiPresentation = 1u << 10,
    };

    template<>
    inline constexpr bool kIsFlagSet<CharFlags> = true;

    constexpr uint32_t kHyphenCp = '-';
    constexpr uint32_t kEllipsisCp = 0x2026;

    struct TextChar {
        uint32_t cp = 0;
        uint32_t byte = 0;
        float x = 0.0f;
        float advance = 0.0f;
        CharFlags flags = CharFlags::None;
        uint16_t run = 0;
    };

    struct TextLine {
        uint32_t first = 0;
        uint32_t last = 0;
        uint32_t contentEnd = 0;
        float width = 0.0f;
        float indent = 0.0f;
        bool hyphen = false;
        bool forced = false;
        bool ellipsis = false;
        uint32_t separators = 0;
        uint32_t cjkGaps = 0;
        float top = 0.0f;
        float height = 0.0f;
        float baseline = 0.0f;
    };

    struct TextRunMetrics {
        float ascent = 0.0f;
        float descent = 0.0f;
        float above = 0.0f;
        float below = 0.0f;
        float raise = 0.0f;
        bool lineTop = false;
        bool lineBottom = false;
    };

    struct TextLayoutResult {
        std::string display;
        std::vector<TextChar> chars;
        std::vector<TextLine> lines;
        float longestLine = 0.0f;
        float hyphenAdvance = 0.0f;
        float ellipsisAdvance = 0.0f;
        float tabWidth = 0.0f;
        std::vector<TextRunMetrics> runMetrics;
        float height = 0.0f;
        bool clamped = false;
    };

    struct TextLayoutCache {
        std::string source;
        TextStyle style;
        const void *glyphs = nullptr;
        const void *font = nullptr;
        bool prepared = false;
        bool laidOut = false;
        float maxWidth = -1.0f;
        uint32_t revision = 0;
        uint32_t generation = 0;
        TextLayoutResult result;
    };

    struct TextSpanRect {
        float x = 0.0f, y = 0.0f, w = 0.0f, h = 0.0f;
    };

    struct TextSpanPlacementKey {
        uint32_t generation = 0;
        float width = -1.0f;
        float left = 0.0f;
        float top = 0.0f;
        TextAlign textAlign = TextAlign::Start;
        TextAlignLastMode alignLast = TextAlignLastMode::Auto;

        bool operator==(const TextSpanPlacementKey &) const = default;
    };

    struct TextSpanPlacement {
        TextSpanPlacementKey key;
        std::vector<std::optional<TextSpanRect>> bounds;
    };

    struct TextCaches {
        TextLayoutCache layout;
        TextLayoutCache minContent;
        TextSpanPlacement spans;
        uint32_t revision = 1;
    };
}

#endif
