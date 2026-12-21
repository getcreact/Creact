#ifndef CREACT_RENDER_PRIMITIVE_NODE_H
#define CREACT_RENDER_PRIMITIVE_NODE_H

#include "layout/scroll_state.h"
#include "layout/paint/paint_bits.h"
#include "render/font_weight.h"
#include "render/layout_spec.h"
#include "render/node_media.h"
#include "render/prop_map.h"
#include "render/style/blend_mode.h"
#include "render/style/color.h"
#include "render/style/gradient/gradient_spec.h"
#include "render/style/length_percentage.h"
#include "render/style/paint_effects.h"
#include "render/style/shadow_parser.h"
#include "render/style/transform_parser.h"
#include "render/style/transform_properties.h"
#include "render/text_input_state.h"
#include "render/text_layout_cache.h"
#include "render/text_params.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

typedef struct YGNode *YGNodeRef;

namespace creact {
    constexpr float kDefaultFontSize = 16.0f;
    constexpr int kDefaultFontWeight = kFontWeightNormal;
    constexpr float kUnsetSideWidth = -1.0f;
    constexpr Color kDefaultTextColor{1, 1, 1, 1};

    enum class PrimitiveType : uint8_t {
        Box,
        Text,
        Image,
        NineSlice,
        Sprite,
        TextInput,
        Svg,
    };

    enum class OverflowMode : uint8_t {
        Visible = 0,
        Hidden = 1,
        Scroll = 2,
        Clip = 3,
    };

    PrimitiveType primitiveTypeFromString(const char *s);

    const char *primitiveTypeToString(PrimitiveType t);

    struct NodeAnimator;

    struct CornerRadius {
        float value = 0;
        bool percent = false;
    };

    enum class OutlineMode : uint8_t { None, Solid, Auto, Other };

    struct DecorPaint {
        ShadowList boxShadow{};
        ShadowSpec filterDropShadow;
        bool filtersDropShadow = false;
        GradientSpec backgroundGradient;
    };

    inline const DecorPaint kDefaultDecorPaint{};
    inline const FilterEffects kNoFilterEffects{};
    inline const TransformParts kNoTransformParts{};
    inline const ShadowList kNoShadows{};

    struct PrimitiveNode {
        PrimitiveNode();
        PrimitiveNode(PrimitiveNode &&) noexcept;
        PrimitiveNode &operator=(PrimitiveNode &&) noexcept;
        ~PrimitiveNode();

        PrimitiveType type = PrimitiveType::Box;
        PropMap props;
        std::vector<std::string> classNames;
        PrimitiveNode *parent = nullptr;
        std::vector<PrimitiveNode *> children;

        YGNodeRef yoga = nullptr;
        std::unique_ptr<NodeAnimator> animator;
        OverflowMode overflow = OverflowMode::Visible;
        OverflowMode overflowX = OverflowMode::Visible;
        OverflowMode overflowY = OverflowMode::Visible;

        struct OverflowSpec {
            std::optional<OverflowMode> both;
            std::optional<OverflowMode> x;
            std::optional<OverflowMode> y;
        } overflowSpec;

        bool pointerEventsNone = false;
        bool topLayerModal = false;
        uint32_t topLayer = 0;
        std::vector<MixedLengthSlot> mixedLengths;
        bool rowGapSet = false;
        bool columnGapSet = false;
        bool styleStale = true;
        bool styleStaleBelow = false;
        float heightPercent = std::numeric_limits<float>::quiet_NaN();
        LayoutSpec layoutSpec;

        struct Layout {
            float x = 0, y = 0, w = 0, h = 0;
            float scrollY = 0;
            float scrollVelocity = 0;
            float contentH = 0;
            float scrollX = 0;
            float scrollVelocityX = 0;
            float contentW = 0;
            float padL = 0, padT = 0, padR = 0, padB = 0;
        } layout;

        ScrollState scroll;

        struct Paint {
            enum class CurrentColor : uint16_t {
                None = 0,
                BorderColor = 1u << 0,
                BorderTopColor = 1u << 1,
                BorderRightColor = 1u << 2,
                BorderBottomColor = 1u << 3,
                BorderLeftColor = 1u << 4,
                Background = 1u << 5,
                ImageTint = 1u << 6,
                BackgroundAccent = 1u << 7,
                BorderAccent = 1u << 8,
                BorderAccentText = 1u << 9,
            };

            enum class BorderSideColor : uint8_t {
                None = 0,
                Top = 1u << 0,
                Right = 1u << 1,
                Bottom = 1u << 2,
                Left = 1u << 3,
            };

            friend constexpr CurrentColor operator|(CurrentColor a, CurrentColor b) {
                return static_cast<CurrentColor>(static_cast<uint16_t>(a) | static_cast<uint16_t>(b));
            }

            friend constexpr CurrentColor operator&(CurrentColor a, CurrentColor b) {
                return static_cast<CurrentColor>(static_cast<uint16_t>(a) & static_cast<uint16_t>(b));
            }

            friend constexpr CurrentColor operator~(CurrentColor a) {
                return static_cast<CurrentColor>(static_cast<uint16_t>(~static_cast<uint16_t>(a)));
            }

            friend constexpr bool has(CurrentColor set, CurrentColor bits) {
                return (set & bits) != CurrentColor::None;
            }

            friend constexpr BorderSideColor operator|(BorderSideColor a, BorderSideColor b) {
                return static_cast<BorderSideColor>(static_cast<uint8_t>(a) | static_cast<uint8_t>(b));
            }

            friend constexpr BorderSideColor operator&(BorderSideColor a, BorderSideColor b) {
                return static_cast<BorderSideColor>(static_cast<uint8_t>(a) & static_cast<uint8_t>(b));
            }

            friend constexpr BorderSideColor operator~(BorderSideColor a) {
                return static_cast<BorderSideColor>(static_cast<uint8_t>(~static_cast<uint8_t>(a)));
            }

            friend constexpr bool has(BorderSideColor set, BorderSideColor bits) {
                return (set & bits) != BorderSideColor::None;
            }

            float opacity = 1;
            BlendMode blendMode = BlendMode::Normal;
            int zIndex = 0;
            OutlineMode outlineStyle = OutlineMode::None;
            bool outlineColorSet = false;
            bool outlineStyleSet = false;
            bool focusVisible = false;
            float outlineWidth = 3.0f;
            float outlineOffset = 0.0f;
            Color outlineColor = kTransparent;
            TransformMatrix2x3 transform;
            PaintEffects fx;

            Color background = kTransparent;
            Color borderColor = kTransparent;
            Color textColor = kDefaultTextColor;
            float borderWidth = 0;
            float borderRadius = 0;
            float borderRadiusTL = 0;
            float borderRadiusTR = 0;
            float borderRadiusBR = 0;
            float borderRadiusBL = 0;
            CornerRadius borderRadiusSpec[4];
            float borderTopW = kUnsetSideWidth;
            float borderRightW = kUnsetSideWidth;
            float borderBottomW = kUnsetSideWidth;
            float borderLeftW = kUnsetSideWidth;
            Color borderTopC = kTransparent;
            Color borderRightC = kTransparent;
            Color borderBottomC = kTransparent;
            Color borderLeftC = kTransparent;
            BorderSideColor borderSideColorSet = BorderSideColor::None;
            std::string fontFamily;
            float fontSize = kDefaultFontSize;
            LengthPercentage fontSizeSpec{0.0f, kDefaultFontSize};
            int fontWeight = kDefaultFontWeight;
            std::string textValue;
            std::string cursor;
            float letterSpacing = 0.0f;
            bool textOverflowEllipsis = false;
            TextAlign textAlign = TextAlign::Start;
            LineHeightUnit lineHeightUnit = LineHeightUnit::Normal;
            float lineHeightValue = 0.0f;
            PaintBits explicitMask = PaintBits::None;
            CurrentColor currentColorMask = CurrentColor::None;
            TextParams text;

            const DecorPaint &decor() const { return decor_ ? *decor_ : kDefaultDecorPaint; }

            bool hasDecor() const { return decor_ != nullptr; }

            DecorPaint &editDecor();

            const ShadowList &textShadow() const { return textShadow_ ? *textShadow_ : kNoShadows; }

            bool hasTextShadow() const { return textShadow_ != nullptr; }

            ShadowList &editTextShadow();

            const FilterEffects &filters() const { return filters_ ? *filters_ : kNoFilterEffects; }

            bool hasFilters() const { return filters_ != nullptr; }

            FilterEffects &editFilters();

            const TransformParts &transformParts() const {
                return transformParts_ ? *transformParts_ : kNoTransformParts;
            }

            bool hasTransformParts() const { return transformParts_ != nullptr; }

            TransformParts &editTransformParts();

            size_t sideBytes() const;

        private:
            std::unique_ptr<DecorPaint> decor_;
            std::unique_ptr<ShadowList> textShadow_;
            std::unique_ptr<FilterEffects> filters_;
            std::unique_ptr<TransformParts> transformParts_;
        } paint;

        uint32_t handle = 0;
        bool dirtyPaint = true;
        bool styleApplied = false;

        const TextInputState &input() const { return input_ ? *input_ : kNoTextInput; }

        bool hasInput() const { return input_ != nullptr; }

        TextInputState &editInput();

        const MediaState &media() const { return media_ ? *media_ : kNoMedia; }

        bool hasMedia() const { return media_ != nullptr; }

        MediaState &editMedia();

        TextCaches &textCaches() const;

        bool hasTextCaches() const { return textCaches_ != nullptr; }

        size_t footprintBytes() const;

    private:
        std::unique_ptr<TextInputState> input_;
        std::unique_ptr<MediaState> media_;
        mutable std::unique_ptr<TextCaches> textCaches_;
    };
}

#endif
