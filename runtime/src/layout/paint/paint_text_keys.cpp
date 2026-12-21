#include "layout/paint/paint_handlers.h"

#include "layout/paint/paint_bits.h"
#include "layout/paint/paint_text_values.h"
#include "layout/paint/paint_values.h"
#include "layout/yoga/layout_defaults.h"
#include "render/style/css_number.h"
#include "render/style/css_parts.h"

#include <algorithm>
#include <optional>
#include <string>

namespace creact {
    namespace {
        constexpr float kDefaultTabSize = 8.0f;

        constexpr CssKeyword<TextAlign> kTextAligns[] = {
            {"start", TextAlign::Start},           {"left", TextAlign::Start},     {"center", TextAlign::Center},
            {"-webkit-center", TextAlign::Center}, {"right", TextAlign::End},      {"end", TextAlign::End},
            {"-webkit-right", TextAlign::End},     {"justify", TextAlign::Justify}
        };

        constexpr CssKeyword<TextTransformMode> kTextTransforms[] = {
            {"none", TextTransformMode::None},
            {"uppercase", TextTransformMode::Uppercase},
            {"lowercase", TextTransformMode::Lowercase},
            {"capitalize", TextTransformMode::Capitalize}
        };

        constexpr CssKeyword<WhiteSpaceMode> kWhiteSpaces[] = {
            {"normal", WhiteSpaceMode::Normal},    {"nowrap", WhiteSpaceMode::NoWrap},
            {"pre", WhiteSpaceMode::Pre},          {"pre-wrap", WhiteSpaceMode::PreWrap},
            {"pre-line", WhiteSpaceMode::PreLine}, {"break-spaces", WhiteSpaceMode::BreakSpaces}
        };

        constexpr CssKeyword<WordBreakMode> kWordBreaks[] = {
            {"normal", WordBreakMode::Normal},
            {"break-all", WordBreakMode::BreakAll},
            {"keep-all", WordBreakMode::KeepAll},
            {"break-word", WordBreakMode::BreakWord}
        };

        constexpr CssKeyword<OverflowWrapMode> kOverflowWraps[] = {
            {"normal", OverflowWrapMode::Normal},
            {"anywhere", OverflowWrapMode::Anywhere},
            {"break-word", OverflowWrapMode::BreakWord}
        };

        constexpr CssKeyword<HyphensMode> kHyphens[] = {
            {"manual", HyphensMode::Manual}, {"none", HyphensMode::None}, {"auto", HyphensMode::Auto}
        };

        constexpr CssKeyword<TextAlignLastMode> kAlignLasts[] = {
            {"auto", TextAlignLastMode::Auto},      {"start", TextAlignLastMode::Start},
            {"left", TextAlignLastMode::Start},     {"end", TextAlignLastMode::End},
            {"right", TextAlignLastMode::End},      {"center", TextAlignLastMode::Center},
            {"justify", TextAlignLastMode::Justify}
        };

        constexpr CssKeyword<VerticalAlignKind> kVerticalAligns[] = {
            {"baseline", VerticalAlignKind::Baseline},
            {"sub", VerticalAlignKind::Sub},
            {"super", VerticalAlignKind::Super},
            {"text-top", VerticalAlignKind::TextTop},
            {"text-bottom", VerticalAlignKind::TextBottom},
            {"middle", VerticalAlignKind::Middle},
            {"top", VerticalAlignKind::Top},
            {"bottom", VerticalAlignKind::Bottom}
        };

        bool isAbsolute(const TextLength &length) {
            return length.unit == TextLengthUnit::None || length.unit == TextLengthUnit::Px;
        }

        struct TabSize {
            float value = kDefaultTabSize;
            bool px = false;
        };

        std::optional<TabSize> tabSizeOf(const PropValue &v) {
            const auto length = textLengthOf(v);
            if (!length || !isAbsolute(*length)) return std::nullopt;

            return TabSize{std::max(0.0f, length->value), length->unit == TextLengthUnit::Px};
        }

        std::optional<float> wordSpacingOf(const PropValue &v) {
            if (propIs(v, "normal")) return 0.0f;

            const auto length = textLengthOf(v);
            if (!length || !isAbsolute(*length)) return std::nullopt;

            return length->value;
        }

        std::optional<TextLength> textIndentOf(const PropValue &v) {
            const auto length = textLengthOf(v);
            if (!length || length->unit == TextLengthUnit::Em) return std::nullopt;

            return length;
        }

        std::optional<int> lineClampOf(const PropValue &v) {
            if (const auto *d = std::get_if<double>(&v)) return std::max(0, clampToInt(*d));

            if (propIs(v, "none")) return 0;

            const auto length = textLengthOf(v);
            if (!length || length->unit != TextLengthUnit::None) return std::nullopt;

            return std::max(0, clampToInt(length->value));
        }

        std::optional<VerticalAlignSpec> verticalAlignOf(const PropValue &v) {
            if (const auto kind = propKeyword<VerticalAlignKind>(v, kVerticalAligns)) return VerticalAlignSpec{*kind};

            const auto length = textLengthOf(v);
            if (!length || length->unit == TextLengthUnit::Em) return std::nullopt;

            const bool percent = length->unit == TextLengthUnit::Percent;

            return VerticalAlignSpec{percent ? VerticalAlignKind::Percent : VerticalAlignKind::Length, length->value};
        }
    }

    void applyTextAlign(PrimitiveNode *node, const PropValue &v) {
        const auto align = reportedIfInvalid("textAlign", v, propKeyword<TextAlign>(v, kTextAligns));
        node->paint.textAlign = align.value_or(TextAlign::Start);
        setPaintBit(node, PaintBits::TextAlign, align.has_value());
    }

    void applyTextTransform(PrimitiveNode *node, const PropValue &v) {
        const auto transform = reportedIfInvalid("textTransform", v,
                                                 propKeyword<TextTransformMode>(v, kTextTransforms));
        node->paint.text.transform = transform.value_or(TextTransformMode::None);
        setPaintBit(node, PaintBits::TextTransform, transform.has_value());
    }

    void applyWhiteSpace(PrimitiveNode *node, const PropValue &v) {
        const auto mode = reportedIfInvalid("whiteSpace", v, propKeyword<WhiteSpaceMode>(v, kWhiteSpaces));
        node->paint.text.whiteSpace = mode.value_or(defaultWhiteSpace(node));
        setPaintBit(node, PaintBits::WhiteSpace, mode.has_value());
    }

    void applyTextOverflow(PrimitiveNode *node, const PropValue &v) {
        if (const auto *s = std::get_if<std::string>(&v)) node->paint.textOverflowEllipsis = *s == "ellipsis";
        else if (isReset(v)) node->paint.textOverflowEllipsis = false;
    }

    void applyWordBreak(PrimitiveNode *node, const PropValue &v) {
        const auto mode = reportedIfInvalid("wordBreak", v, propKeyword<WordBreakMode>(v, kWordBreaks));
        node->paint.text.wordBreak = mode.value_or(WordBreakMode::Normal);
        setTextBit(node, TextBits::WordBreak, mode.has_value());
    }

    void applyOverflowWrap(PrimitiveNode *node, const PropValue &v) {
        const auto mode = reportedIfInvalid("overflowWrap", v, propKeyword<OverflowWrapMode>(v, kOverflowWraps));
        node->paint.text.overflowWrap = mode.value_or(OverflowWrapMode::Normal);
        setTextBit(node, TextBits::OverflowWrap, mode.has_value());
    }

    void applyHyphens(PrimitiveNode *node, const PropValue &v) {
        const auto mode = reportedIfInvalid("hyphens", v, propKeyword<HyphensMode>(v, kHyphens));
        node->paint.text.hyphens = mode.value_or(HyphensMode::Manual);
        setTextBit(node, TextBits::Hyphens, mode.has_value());
    }

    void applyTabSize(PrimitiveNode *node, const PropValue &v) {
        const auto tab = reportedIfInvalid("tabSize", v, tabSizeOf(v));
        node->paint.text.tabSize = tab.value_or(TabSize{}).value;
        node->paint.text.tabSizePx = tab.value_or(TabSize{}).px;
        setTextBit(node, TextBits::TabSize, tab.has_value());
    }

    void applyWordSpacing(PrimitiveNode *node, const PropValue &v) {
        const auto spacing = reportedIfInvalid("wordSpacing", v, wordSpacingOf(v));
        node->paint.text.wordSpacing = spacing.value_or(0.0f);
        setTextBit(node, TextBits::WordSpacing, spacing.has_value());
    }

    void applyTextIndent(PrimitiveNode *node, const PropValue &v) {
        const auto indent = reportedIfInvalid("textIndent", v, textIndentOf(v));
        node->paint.text.textIndent = indent.value_or(TextLength{}).value;
        node->paint.text.textIndentPercent = indent && indent->unit == TextLengthUnit::Percent;
        setTextBit(node, TextBits::TextIndent, indent.has_value());
    }

    void applyTextAlignLast(PrimitiveNode *node, const PropValue &v) {
        const auto mode = reportedIfInvalid("textAlignLast", v, propKeyword<TextAlignLastMode>(v, kAlignLasts));
        node->paint.text.alignLast = mode.value_or(TextAlignLastMode::Auto);
        setTextBit(node, TextBits::TextAlignLast, mode.has_value());
    }

    void applyLineClamp(PrimitiveNode *node, const PropValue &v) {
        node->paint.text.lineClamp = reportedIfInvalid("lineClamp", v, lineClampOf(v)).value_or(0);
    }

    void applyVerticalAlign(PrimitiveNode *node, const PropValue &v) {
        const auto spec = reportedIfInvalid("verticalAlign", v, verticalAlignOf(v));
        node->paint.text.verticalAlign = spec.value_or(VerticalAlignSpec{});
    }
}
