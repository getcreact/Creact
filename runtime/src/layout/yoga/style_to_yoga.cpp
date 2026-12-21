#include "layout/yoga/style_to_yoga.h"

#include "layout/props/sorted_keys.h"
#include "layout/yoga/auto_min_size.h"
#include "layout/yoga/block_flow.h"
#include "layout/yoga/display_style.h"
#include "layout/yoga/flow.h"
#include "layout/yoga/inset_style.h"
#include "layout/yoga/layout_defaults.h"
#include "layout/yoga/mixed_lengths.h"
#include "layout/yoga/overflow_resolve.h"
#include "layout/yoga/preferred_size.h"
#include "layout/yoga/style_values.h"
#include "layout/yoga/yoga_keywords.h"
#include "layout/yoga/yoga_lengths.h"

#include <yoga/Yoga.h>

#include <limits>
#include <optional>
#include <string>
#include <string_view>

namespace creact {
    namespace {
        using StyleSetter = void (*)(PrimitiveNode *, const PropValue &);

        struct StyleKey {
            const char *name;
            StyleSetter set;
        };

        constexpr float kNaN = std::numeric_limits<float>::quiet_NaN();
        const Length kResetLength{LengthUnit::Reset, 0};

        bool isReset(const PropValue &v) {
            return std::holds_alternative<std::monostate>(v);
        }

        template<class E>
        using KeywordParser = E (*)(std::string_view);

        template<class E>
        E keywordOf(const PropValue &v, KeywordParser<E> parse) {
            const auto *s = std::get_if<std::string>(&v);

            return s ? parse(*s) : E::Unset;
        }

        template<auto Field, auto Parse>
        void containerKeyword(PrimitiveNode *n, const PropValue &v) {
            n->layoutSpec.*Field = keywordOf(v, Parse);
            resolveContainer(n);
        }

        template<auto Field, auto Parse>
        void itemAlign(PrimitiveNode *n, const PropValue &v) {
            n->layoutSpec.*Field = keywordOf(v, Parse);
            resolveItem(n);
        }

        template<YGEdge Edge>
        void padding(PrimitiveNode *n, const PropValue &v) {
            const Length l = decodeLength(v);
            if (!assignMixedLength(n, MixedLengthProp::Padding, Edge, l)) setPadding(n->yoga, Edge, l);
        }

        template<YGEdge Edge>
        void margin(PrimitiveNode *n, const PropValue &v) {
            writeMargin(n, Edge, decodeLength(v));
        }

        template<InsetSide Side>
        void inset(PrimitiveNode *n, const PropValue &v) {
            applyInsetStyle(n, Side, v);
        }

        template<YGGutter Gutter>
        void gap(PrimitiveNode *n, const PropValue &v) {
            const Length l = decodeLength(v);
            if (!assignMixedLength(n, MixedLengthProp::Gap, Gutter, l)) setGap(n->yoga, Gutter, l);

            if (Gutter != YGGutterAll) noteSpecificGap(n, Gutter, !isReset(v));
        }

        using LengthSetter = void (*)(YGNodeRef, const Length &);

        template<MixedLengthProp Prop, LengthSetter Set>
        void writeLength(PrimitiveNode *n, const Length &l) {
            if (!assignMixedLength(n, Prop, 0, l)) Set(n->yoga, l);
        }

        template<MixedLengthProp Prop, LengthSetter Set>
        void length(PrimitiveNode *n, const PropValue &v) {
            writeLength<Prop, Set>(n, decodeLength(v));
        }

        bool isAutomatic(const Length &l) {
            return l.unit == LengthUnit::Reset || l.unit == LengthUnit::Auto;
        }

        template<MixedLengthProp Prop, LengthSetter Set, bool LayoutSpec::*Flag, float AutoMinState::*Applied>
        void minLength(PrimitiveNode *n, const PropValue &v) {
            const Length l = decodeLength(v);
            const bool automatic = isAutomatic(l);
            n->layoutSpec.*Flag = !automatic;
            if (n->layoutSpec.hasAutoMin()) n->layoutSpec.editAutoMin().*Applied = kNaN;
            writeLength<Prop, Set>(n, automatic ? kResetLength : l);
        }

        void width(PrimitiveNode *n, const PropValue &v) {
            writeWidth(n, decodeLength(v));
        }

        void height(PrimitiveNode *n, const PropValue &v) {
            writeHeight(n, decodeLength(v));
        }

        void flexBasis(PrimitiveNode *n, const PropValue &v) {
            n->layoutSpec.flexBasisSet = !isReset(v);
            forgetContentBasis(n->layoutSpec);
            length<MixedLengthProp::FlexBasis, setFlexBasis>(n, v);
            if (isReset(v)) resolveItem(n);
        }

        template<float LayoutSpec::*Field>
        void itemNumber(PrimitiveNode *n, const PropValue &v) {
            n->layoutSpec.*Field = flexFactorOf(v).value_or(kNaN);
            resolveItem(n);
        }

        template<std::optional<OverflowMode> PrimitiveNode::OverflowSpec::*Field>
        void overflow(PrimitiveNode *n, const PropValue &v) {
            if (const auto *s = std::get_if<std::string>(&v)) n->overflowSpec.*Field = parseOverflow(*s);
            else if (isReset(v)) n->overflowSpec.*Field = std::nullopt;
            else return;

            resolveOverflow(n);
        }

        bool isBorderBox(const PrimitiveNode *n, const std::string *s) {
            if (s && *s == "border-box") return true;

            if (s && *s == "content-box") return false;

            return defaultsToBorderBox(n);
        }

        void boxSizing(PrimitiveNode *n, const PropValue &v) {
            n->layoutSpec.borderBoxSizing = isBorderBox(n, std::get_if<std::string>(&v));
        }

        void aspectRatio(PrimitiveNode *n, const PropValue &v) {
            const std::optional<float> f = aspectRatioOf(v);
            writeAspectRatio(n, f && *f > 0.0f ? *f : YGUndefined);
        }

        constexpr StyleKey kStyleKeys[] = {
            {"alignContent", containerKeyword<&LayoutSpec::alignContent, alignKeyword>},
            {"alignItems", containerKeyword<&LayoutSpec::alignItems, alignKeyword>},
            {"alignSelf", itemAlign<&LayoutSpec::alignSelf, alignKeyword>},
            {"aspectRatio", aspectRatio},
            {"bottom", inset<InsetSide::Bottom>},
            {"boxSizing", boxSizing},
            {"columnGap", gap<YGGutterColumn>},
            {"contain", applyContainStyle},
            {"display", applyDisplayStyle},
            {"flex", itemNumber<&LayoutSpec::flex>},
            {"flexBasis", flexBasis},
            {"flexDirection", containerKeyword<&LayoutSpec::flexDirection, flexDirectionKeyword>},
            {"flexFlow", applyFlexFlowStyle},
            {"flexGrow", itemNumber<&LayoutSpec::flexGrow>},
            {"flexShrink", itemNumber<&LayoutSpec::flexShrink>},
            {"flexWrap", containerKeyword<&LayoutSpec::flexWrap, flexWrapKeyword>},
            {"gap", gap<YGGutterAll>},
            {"height", height},
            {"inset", inset<InsetSide::All>},
            {"justifyContent", containerKeyword<&LayoutSpec::justifyContent, justifyKeyword>},
            {"justifyItems", containerKeyword<&LayoutSpec::justifyItems, justifySelfKeyword>},
            {"justifySelf", itemAlign<&LayoutSpec::justifySelf, justifySelfKeyword>},
            {"left", inset<InsetSide::Left>},
            {"margin", margin<YGEdgeAll>},
            {"marginBottom", margin<YGEdgeBottom>},
            {"marginHorizontal", margin<YGEdgeHorizontal>},
            {"marginLeft", margin<YGEdgeLeft>},
            {"marginRight", margin<YGEdgeRight>},
            {"marginTop", margin<YGEdgeTop>},
            {"marginVertical", margin<YGEdgeVertical>},
            {"marginX", margin<YGEdgeHorizontal>},
            {"marginY", margin<YGEdgeVertical>},
            {"maxHeight", length<MixedLengthProp::MaxHeight, setMaxHeight>},
            {"maxWidth", length<MixedLengthProp::MaxWidth, setMaxWidth>},
            {"minHeight",
             minLength<MixedLengthProp::MinHeight, setMinHeight, &LayoutSpec::minHeightSet, &AutoMinState::height>},
            {"minWidth",
             minLength<MixedLengthProp::MinWidth, setMinWidth, &LayoutSpec::minWidthSet, &AutoMinState::width>},
            {"overflow", overflow<&PrimitiveNode::OverflowSpec::both>},
            {"overflowX", overflow<&PrimitiveNode::OverflowSpec::x>},
            {"overflowY", overflow<&PrimitiveNode::OverflowSpec::y>},
            {"padding", padding<YGEdgeAll>},
            {"paddingBottom", padding<YGEdgeBottom>},
            {"paddingHorizontal", padding<YGEdgeHorizontal>},
            {"paddingLeft", padding<YGEdgeLeft>},
            {"paddingRight", padding<YGEdgeRight>},
            {"paddingTop", padding<YGEdgeTop>},
            {"paddingVertical", padding<YGEdgeVertical>},
            {"paddingX", padding<YGEdgeHorizontal>},
            {"paddingY", padding<YGEdgeVertical>},
            {"position", applyPositionStyle},
            {"right", inset<InsetSide::Right>},
            {"rowGap", gap<YGGutterRow>},
            {"top", inset<InsetSide::Top>},
            {"width", width},
        };

        static_assert(namesAreSorted(kStyleKeys), "kStyleKeys must be sorted by name");

        StyleSetter lookupStyleSetter(std::string_view key) {
            const StyleKey *entry = findByName(kStyleKeys, key);

            return entry ? entry->set : nullptr;
        }
    }

    void applyStyleKey(PrimitiveNode *node, std::string_view key, const PropValue &value) {
        if (!node || !node->yoga) return;

        if (StyleSetter set = lookupStyleSetter(key)) set(node, value);
    }

    bool isStyleKey(std::string_view key) {
        return lookupStyleSetter(key) != nullptr;
    }
}
