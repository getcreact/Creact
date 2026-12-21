#include "layout/yoga/flow.h"

#include "layout/yoga/auto_min_size.h"
#include "layout/yoga/block_flow.h"
#include "layout/yoga/box_sizing.h"
#include "layout/yoga/display_mode.h"
#include "layout/yoga/layout_defaults.h"
#include "layout/yoga/layout_warn.h"
#include "layout/yoga/yoga_keywords.h"

#include <yoga/Yoga.h>

#include <cmath>

namespace creact {
    namespace {
        bool isReplaced(const PrimitiveNode *n) {
            return n->type == PrimitiveType::Image || n->type == PrimitiveType::Svg;
        }

        bool joinsInlineRun(const PrimitiveNode *n) {
            return isInlineLevel(n->layoutSpec.display) ||
                   (isReplaced(n) && n->layoutSpec.display == DisplayMode::Block);
        }

        bool runsInline(const PrimitiveNode *n) {
            return n->yoga && YGNodeStyleGetFlexDirection(n->yoga) == YGFlexDirectionRow &&
                   YGNodeStyleGetFlexWrap(n->yoga) == YGWrapWrap;
        }

        PrimitiveNode *formattingBox(PrimitiveNode *n) {
            while (n && n->layoutSpec.display == DisplayMode::Contents) n = n->parent;

            return n;
        }

        template<class Fn>
        void forEachFormattingChild(PrimitiveNode *n, Fn &&fn) {
            for (PrimitiveNode *c: n->children) {
                if (c->layoutSpec.display == DisplayMode::Contents) forEachFormattingChild(c, fn);
                else fn(c);
            }
        }

        template<class Pred>
        bool anyFormattingChild(const PrimitiveNode *n, Pred &&pred) {
            for (const PrimitiveNode *c: n->children) {
                const bool match = c->layoutSpec.display == DisplayMode::Contents ? anyFormattingChild(c, pred)
                                                                                  : pred(c);
                if (match) return true;
            }

            return false;
        }

        bool isInFlowBlockLevel(const PrimitiveNode *n) {
            return isInFlow(n) && !joinsInlineRun(n);
        }

        bool hasOnlyInlineChildren(const PrimitiveNode *n) {
            return anyFormattingChild(n, isInFlow) && !anyFormattingChild(n, isInFlowBlockLevel);
        }

        bool flowsInline(PrimitiveNode *n) {
            const DisplayMode d = n->layoutSpec.display;

            return d == DisplayMode::Inline || (isBlockFlow(d) && hasOnlyInlineChildren(n));
        }

        YGJustify justifyFromBlockAlignContent(AlignMode mode) {
            switch (mode) {
                case AlignMode::Center:
                case AlignMode::SpaceAround:
                case AlignMode::SpaceEvenly: return YGJustifyCenter;
                case AlignMode::End: return YGJustifyFlexEnd;
                default: return YGJustifyFlexStart;
            }
        }

        void setContainer(YGNodeRef y, YGFlexDirection dir, YGWrap wrap, YGJustify justify, YGAlign items,
                          YGAlign content) {
            YGNodeStyleSetDisplay(y, YGDisplayFlex);
            YGNodeStyleSetFlexDirection(y, dir);
            YGNodeStyleSetFlexWrap(y, wrap);
            YGNodeStyleSetJustifyContent(y, justify);
            YGNodeStyleSetAlignItems(y, items);
            YGNodeStyleSetAlignContent(y, content);
        }

        void resolveFlexContainer(PrimitiveNode *n) {
            const LayoutSpec &s = n->layoutSpec;
            const bool native = usesNativeDefaults(n);
            setContainer(n->yoga,
                         yogaFlexDirection(s.flexDirection, native ? YGFlexDirectionColumn : YGFlexDirectionRow),
                         yogaWrap(s.flexWrap, YGWrapNoWrap), yogaJustify(s.justifyContent, YGJustifyFlexStart),
                         yogaAlign(s.alignItems, YGAlignStretch),
                         yogaAlign(s.alignContent, native ? YGAlignFlexStart : YGAlignStretch));
        }

        void resolveStackContainer(PrimitiveNode *n) {
            const LayoutSpec &s = n->layoutSpec;
            const bool grid = isGrid(s.display);
            if (grid) {
                warnLayoutOnce("display-grid",
                               "display: grid is laid out as a single-column stack (no grid tracks, placement or "
                               "spans); justify-items/justify-self align items across it");
            }

            setContainer(n->yoga, YGFlexDirectionColumn, YGWrapNoWrap, justifyFromBlockAlignContent(s.alignContent),
                         grid ? yogaAlign(s.justifyItems, YGAlignStretch) : YGAlignStretch, YGAlignFlexStart);
        }

        void resolveInlineContainer(PrimitiveNode *n) {
            setContainer(n->yoga, YGFlexDirectionRow, YGWrapWrap, YGJustifyFlexStart, YGAlignFlexStart,
                         YGAlignFlexStart);
        }

        float flexGrowOf(const LayoutSpec &s) {
            if (!std::isnan(s.flexGrow)) return s.flexGrow;

            return s.flex > 0.0f ? s.flex : 0.0f;
        }

        void setFlexBasisOf(YGNodeRef y, const LayoutSpec &s, bool native) {
            if (native && s.flex > 0.0f) YGNodeStyleSetFlexBasis(y, 0.0f);
            else if (!native && !std::isnan(s.flex)) YGNodeStyleSetFlexBasisPercent(y, 0.0f);
            else YGNodeStyleSetFlexBasisAuto(y);
        }

        float defaultFlexShrink(bool native) {
            return native ? 0.0f : 1.0f;
        }

        void setFlexItem(PrimitiveNode *c) {
            const LayoutSpec &s = c->layoutSpec;
            const bool native = usesNativeDefaults(c);
            YGNodeStyleSetFlexGrow(c->yoga, flexGrowOf(s));
            YGNodeStyleSetFlexShrink(c->yoga, std::isnan(s.flexShrink) ? defaultFlexShrink(native) : s.flexShrink);
            if (!s.flexBasisSet) {
                setFlexBasisOf(c->yoga, s, native);
                forgetContentBasis(c->layoutSpec);
            }

            YGNodeStyleSetAlignSelf(c->yoga, yogaAlign(s.alignSelf, YGAlignAuto));
        }

        YGAlign stackItemAlign(const PrimitiveNode *c, const PrimitiveNode *p) {
            if (runsInline(p)) return YGAlignAuto;

            if (isGrid(p->layoutSpec.display)) return yogaAlign(c->layoutSpec.justifySelf, YGAlignAuto);

            return isInlineLevel(c->layoutSpec.display) || isReplaced(c) ? YGAlignFlexStart : YGAlignAuto;
        }

        void setStackItem(PrimitiveNode *c, const PrimitiveNode *p) {
            YGNodeStyleSetFlexGrow(c->yoga, 0.0f);
            YGNodeStyleSetFlexShrink(c->yoga, 0.0f);
            if (!c->layoutSpec.flexBasisSet) {
                YGNodeStyleSetFlexBasisAuto(c->yoga);
                forgetContentBasis(c->layoutSpec);
            }

            YGNodeStyleSetAlignSelf(c->yoga, stackItemAlign(c, p));
        }

        bool keepsFlow(const PrimitiveNode *box, const PrimitiveNode *child) {
            if (!child || child->layoutSpec.display == DisplayMode::Contents || !isInFlow(child)) return false;

            return joinsInlineRun(child) == runsInline(box);
        }

        bool keepsFlowWithout(const PrimitiveNode *box, const PrimitiveNode *removed) {
            if (removed->layoutSpec.display == DisplayMode::Contents) return false;

            if (!isInFlow(removed)) return true;

            if (runsInline(box)) return joinsInlineRun(removed) && anyFormattingChild(box, isInFlow);

            return joinsInlineRun(removed) || anyFormattingChild(box, isInFlowBlockLevel);
        }

        void resolveFlowOf(PrimitiveNode *box) {
            const bool wasInline = runsInline(box);
            resolveContainer(box);
            if (wasInline != runsInline(box)) resolveChildItems(box);
        }
    }

    void resolveAfterRemoval(PrimitiveNode *parent, const PrimitiveNode *removed) {
        PrimitiveNode *box = formattingBox(parent);
        if (box && isBlockFlow(box->layoutSpec.display) && !keepsFlowWithout(box, removed)) resolveFlowOf(box);
    }

    void initYogaNode(PrimitiveNode *node) {
        if (!node || !node->yoga) return;

        syncBoxSizing(node);
        YGNodeStyleSetPositionType(node->yoga,
                                   usesNativeDefaults(node) ? YGPositionTypeRelative : YGPositionTypeStatic);
        resolveContainer(node);
    }

    bool hasMeasureFunc(PrimitiveType type) {
        return type == PrimitiveType::Text || type == PrimitiveType::Image || type == PrimitiveType::TextInput ||
               type == PrimitiveType::Svg;
    }

    bool formsBlockFlow(const PrimitiveNode *container) {
        const DisplayMode d = container->layoutSpec.display;

        return container->yoga && !isFlexContainer(d) && !isGrid(d) && d != DisplayMode::None &&
               d != DisplayMode::Contents && !runsInline(container);
    }

    PrimitiveNode *formattingParent(const PrimitiveNode *node) {
        return node ? formattingBox(node->parent) : nullptr;
    }

    bool mainAxisIsRow(const PrimitiveNode *container) {
        if (!container || !container->yoga) return false;

        const YGFlexDirection d = YGNodeStyleGetFlexDirection(container->yoga);

        return d == YGFlexDirectionRow || d == YGFlexDirectionRowReverse;
    }

    void resolveContainer(PrimitiveNode *node) {
        if (!node || !node->yoga) return;

        const DisplayMode d = node->layoutSpec.display;
        if (d == DisplayMode::None) YGNodeStyleSetDisplay(node->yoga, YGDisplayNone);
        else if (d == DisplayMode::Contents) YGNodeStyleSetDisplay(node->yoga, YGDisplayContents);
        else if (isFlexContainer(d)) resolveFlexContainer(node);
        else if (flowsInline(node)) resolveInlineContainer(node);
        else resolveStackContainer(node);
    }

    void resolveItem(PrimitiveNode *node) {
        if (!node || !node->yoga) return;

        const PrimitiveNode *p = formattingParent(node);
        if (!p || !p->yoga || isFlexContainer(p->layoutSpec.display)) setFlexItem(node);
        else setStackItem(node, p);

        resolveAutoMargins(node);
    }

    void resolveChildItems(PrimitiveNode *node) {
        if (node) forEachFormattingChild(node, resolveItem);
    }

    void resolveAfterTreeChange(PrimitiveNode *parent, PrimitiveNode *child) {
        PrimitiveNode *box = formattingBox(parent);
        if (box && isBlockFlow(box->layoutSpec.display) && !keepsFlow(box, child)) resolveFlowOf(box);

        if (!child) return;

        resolveItem(child);
        if (child->layoutSpec.display == DisplayMode::Contents) resolveChildItems(child);
    }
}
