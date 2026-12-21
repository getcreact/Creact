#ifndef CREACT_RENDER_LAYOUT_SPEC_H
#define CREACT_RENDER_LAYOUT_SPEC_H

#include "render/prop_map.h"
#include "render/style/length_percentage.h"

#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>

namespace creact {
    enum class MixedLengthProp : uint8_t {
        Width,
        Height,
        MinWidth,
        MinHeight,
        MaxWidth,
        MaxHeight,
        FlexBasis,
        Padding,
        Margin,
        Position,
        Gap,
    };

    struct LengthExpr;

    struct MixedLengthSlot {
        MixedLengthProp prop = MixedLengthProp::Width;
        int edge = 0;
        LengthPercentage value;
        std::shared_ptr<const LengthExpr> expr;
        float baseW = std::numeric_limits<float>::quiet_NaN();
        float baseH = std::numeric_limits<float>::quiet_NaN();
        float viewportW = std::numeric_limits<float>::quiet_NaN();
        float viewportH = std::numeric_limits<float>::quiet_NaN();
    };

    enum class DisplayMode : uint8_t {
        Block,
        Inline,
        InlineBlock,
        Flex,
        InlineFlex,
        Grid,
        InlineGrid,
        Contents,
        None,
    };

    enum class PositionMode : uint8_t { Static, Relative, Absolute, Fixed, Sticky };

    enum class FlexDirectionMode : uint8_t { Unset, Row, RowReverse, Column, ColumnReverse };

    enum class FlexWrapMode : uint8_t { Unset, NoWrap, Wrap, WrapReverse };

    enum class JustifyMode : uint8_t { Unset, Start, Center, End, SpaceBetween, SpaceAround, SpaceEvenly };

    enum class AlignMode : uint8_t {
        Unset,
        Start,
        Center,
        End,
        Stretch,
        Baseline,
        SpaceBetween,
        SpaceAround,
        SpaceEvenly,
    };

    enum class InsetSide : uint8_t { Top, Right, Bottom, Left, All };

    struct InsetSpec {
        PropValue &value(InsetSide side) { return values_[static_cast<size_t>(side)]; }

        const PropValue &value(InsetSide side) const { return values_[static_cast<size_t>(side)]; }

        std::shared_ptr<const LengthExpr> &expr(InsetSide side) { return exprs_[static_cast<size_t>(side)]; }

        const std::shared_ptr<const LengthExpr> &expr(InsetSide side) const {
            return exprs_[static_cast<size_t>(side)];
        }

    private:
        PropValue values_[5];
        std::shared_ptr<const LengthExpr> exprs_[5];
    };

    inline const InsetSpec kNoInsets{};

    struct AutoMinState {
        float width = std::numeric_limits<float>::quiet_NaN();
        float height = std::numeric_limits<float>::quiet_NaN();
        float basis = std::numeric_limits<float>::quiet_NaN();
        uint32_t minContentStamp[2] = {0, 0};
        float minContent[2] = {0.0f, 0.0f};
    };

    inline const AutoMinState kNoAutoMin{};

    enum class RatioSizedAxis : uint8_t { None, Width, Height };

    struct LayoutSpec {
        DisplayMode display = DisplayMode::Block;
        PositionMode position = PositionMode::Static;
        FlexDirectionMode flexDirection = FlexDirectionMode::Unset;
        FlexWrapMode flexWrap = FlexWrapMode::Unset;
        JustifyMode justifyContent = JustifyMode::Unset;
        AlignMode alignItems = AlignMode::Unset;
        AlignMode alignContent = AlignMode::Unset;
        AlignMode justifyItems = AlignMode::Unset;
        AlignMode alignSelf = AlignMode::Unset;
        AlignMode justifySelf = AlignMode::Unset;
        uint8_t autoMarginEdges = 0;
        RatioSizedAxis ratioSizedAxis = RatioSizedAxis::None;
        float flexGrow = std::numeric_limits<float>::quiet_NaN();
        float flexShrink = std::numeric_limits<float>::quiet_NaN();
        float flex = std::numeric_limits<float>::quiet_NaN();
        bool flexBasisSet = false;
        bool minWidthSet = false;
        bool minHeightSet = false;
        bool containLayout = false;
        bool containPaint = false;
        bool borderBoxSizing = false;
        bool hasPaddingOrBorder = false;
        bool childrenNeedAutoMin = true;

        const InsetSpec &insets() const { return insets_ ? *insets_ : kNoInsets; }

        bool hasInsets() const { return insets_ != nullptr; }

        InsetSpec &editInsets();

        const AutoMinState &autoMin() const { return autoMin_ ? *autoMin_ : kNoAutoMin; }

        bool hasAutoMin() const { return autoMin_ != nullptr; }

        AutoMinState &editAutoMin();

        size_t sideBytes() const;

    private:
        std::unique_ptr<InsetSpec> insets_;
        std::unique_ptr<AutoMinState> autoMin_;
    };
}

#endif
