#ifndef CREACT_RENDER_TEXT_PARAMS_H
#define CREACT_RENDER_TEXT_PARAMS_H

#include "core/flags.h"
#include "render/style/color.h"
#include "render/text_metrics.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

namespace creact {
    struct PrimitiveNode;

    struct TextSpan {
        uint32_t handle = 0;
        int32_t parent = -1;
        uint32_t start16 = 0;
        uint32_t end16 = 0;
        uint32_t byteStart = 0;
        uint32_t byteEnd = 0;
        PrimitiveNode *node = nullptr;
    };

    enum class WhiteSpaceMode : uint8_t { Normal, NoWrap, Pre, PreWrap, PreLine, BreakSpaces };

    enum class WordBreakMode : uint8_t { Normal, BreakAll, KeepAll, BreakWord };

    enum class OverflowWrapMode : uint8_t { Normal, Anywhere, BreakWord };

    enum class HyphensMode : uint8_t { None, Manual, Auto };

    enum class TextTransformMode : uint8_t { None, Uppercase, Lowercase, Capitalize };

    enum class TextAlign : uint8_t { Start, Center, End, Justify };

    enum class TextAlignLastMode : uint8_t { Auto, Start, Center, End, Justify };

    enum class LineHeightUnit : uint8_t { Normal, Multiplier, Px };

    enum class DecorationStyle : uint8_t { Solid, Double, Dotted, Dashed, Wavy };

    enum class DecorationLines : uint8_t {
        None = 0,
        Underline = 1u << 0,
        Overline = 1u << 1,
        LineThrough = 1u << 2,
    };

    template<>
    inline constexpr bool kIsFlagSet<DecorationLines> = true;

    struct DecorationLength {
        enum class Kind : uint8_t { Auto, FromFont, Px, Percent };

        Kind kind = Kind::Auto;
        float value = 0.0f;

        bool operator==(const DecorationLength &) const = default;
    };

    struct TextDecorationSpec {
        DecorationLines lines = DecorationLines::None;
        DecorationStyle style = DecorationStyle::Solid;
        bool colorSet = false;
        Color color = kTransparent;
        DecorationLength thickness;
    };

    struct AppliedDecoration {
        DecorationLines lines = DecorationLines::None;
        DecorationStyle style = DecorationStyle::Solid;
        Color color = kTransparent;
        DecorationLength thickness;
        DecorationLength underlineOffset;
        float fontSize = 0.0f;
    };

    constexpr int kMaxAppliedDecorations = 4;

    using AppliedDecorations = std::array<AppliedDecoration, kMaxAppliedDecorations>;

    inline const AppliedDecorations kNoAppliedDecorations{};

    enum class VerticalAlignKind : uint8_t {
        Baseline,
        Sub,
        Super,
        TextTop,
        TextBottom,
        Middle,
        Top,
        Bottom,
        Length,
        Percent
    };

    struct VerticalAlignSpec {
        VerticalAlignKind kind = VerticalAlignKind::Baseline;
        float value = 0.0f;

        bool operator==(const VerticalAlignSpec &) const = default;
    };

    enum class TextBits : uint32_t {
        None = 0,
        FontStyle = 1u << 0,
        WordBreak = 1u << 1,
        OverflowWrap = 1u << 2,
        Hyphens = 1u << 3,
        TabSize = 1u << 4,
        WordSpacing = 1u << 5,
        TextIndent = 1u << 6,
        TextAlignLast = 1u << 7,
        UnderlineOffset = 1u << 8,
        CaretColor = 1u << 9,
    };

    template<>
    inline constexpr bool kIsFlagSet<TextBits> = true;

    struct TextParams {
        FontSlant fontStyle = FontSlant::Normal;
        int8_t fontWeightRelative = 0;
        WhiteSpaceMode whiteSpace = WhiteSpaceMode::Normal;
        TextTransformMode transform = TextTransformMode::None;
        WordBreakMode wordBreak = WordBreakMode::Normal;
        OverflowWrapMode overflowWrap = OverflowWrapMode::Normal;
        HyphensMode hyphens = HyphensMode::Manual;
        TextAlignLastMode alignLast = TextAlignLastMode::Auto;
        float tabSize = 8.0f;
        bool tabSizePx = false;
        bool textIndentPercent = false;
        bool caretColorSet = false;
        uint8_t appliedCount = 0;
        float wordSpacing = 0.0f;
        float textIndent = 0.0f;
        int lineClamp = 0;
        TextDecorationSpec decoration;
        DecorationLength underlineOffset;
        VerticalAlignSpec verticalAlign;
        Color caretColor = kTransparent;
        TextBits explicitMask = TextBits::None;
        int32_t spanIndex = -1;
        std::vector<TextSpan> spans;
        PrimitiveNode *spanOwner = nullptr;
        bool spansDirty = false;

        bool isUppercase() const { return transform == TextTransformMode::Uppercase; }

        const AppliedDecorations &applied() const { return applied_ ? *applied_ : kNoAppliedDecorations; }

        AppliedDecorations &editApplied();

        size_t sideBytes() const;

    private:
        std::unique_ptr<AppliedDecorations> applied_;
    };
}

#endif
