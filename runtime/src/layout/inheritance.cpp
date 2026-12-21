#include "layout/inheritance.h"

#include "layout/inherited_paint.h"
#include "layout/text_measure.h"
#include "layout/text_style_of.h"
#include "render/primitive_node.h"

#include <yoga/Yoga.h>

#include <algorithm>
#include <vector>

namespace creact {
    namespace {
        using Paint = PrimitiveNode::Paint;

        bool measuresText(const PrimitiveNode *node) {
            return node->yoga && (node->type == PrimitiveType::Text || node->type == PrimitiveType::TextInput);
        }

        void inheritFrom(PrimitiveNode *node, const Paint &parent, float textScale) {
            inheritAppearance(node->paint, parent);
            if (inheritMetrics(node->paint, parent, textScale) && measuresText(node)) YGNodeMarkDirty(node->yoga);
        }

        void resolveRootFontSize(PrimitiveNode *node, float textScale) {
            const float size = rootFontSize(node->paint, textScale);
            if (node->paint.fontSize == size) return;

            node->paint.fontSize = size;
            if (measuresText(node)) YGNodeMarkDirty(node->yoga);
        }

        const PrimitiveNode *spanParentNode(const std::vector<TextSpan> &spans, const TextSpan &span,
                                            const PrimitiveNode *owner) {
            if (span.parent < 0) return owner;

            const PrimitiveNode *parentNode = spans[size_t(span.parent)].node;

            return parentNode ? parentNode : owner;
        }

        void inheritSpan(const TextSpan &span, const std::vector<TextSpan> &spans, const PrimitiveNode *owner,
                         float textScale) {
            const Paint &parent = spanParentNode(spans, span, owner)->paint;
            inheritAppearance(span.node->paint, parent);
            inheritMetrics(span.node->paint, parent, textScale);
            resolveDecorations(span.node, &parent);
        }

        void remeasureIfStyleChanged(PrimitiveNode *owner) {
            if (!owner->yoga || YGNodeIsDirty(owner->yoga)) return;

            if (!owner->hasTextCaches()) return;

            const TextLayoutCache &measured = owner->textCaches().layout;
            if (measured.prepared && !(measured.style == textStyleOf(owner->paint))) YGNodeMarkDirty(owner->yoga);
        }

        void walkSpans(PrimitiveNode *owner, float textScale) {
            const std::vector<TextSpan> &spans = owner->paint.text.spans;
            if (spans.empty()) return;

            for (const TextSpan &span: spans) {
                if (span.node) inheritSpan(span, spans, owner, textScale);
            }

            remeasureIfStyleChanged(owner);
        }

        void resolveAccent(PaintEffects &fx, const Paint *parent, const Color &platformAccent) {
            if (fx.accentState == AccentState::Color) return;

            const bool inherits = fx.accentState == AccentState::Inherit && parent;
            fx.accent = inherits ? parent->fx.accent : platformAccent;
        }

        void resolveNode(PrimitiveNode *node, const Paint *parent, const PlatformStyle &platform) {
            if (parent) inheritFrom(node, *parent, platform.textScale);
            else resolveRootFontSize(node, platform.textScale);

            resolveAccent(node->paint.fx, parent, platform.accent);
            node->paint.fx.focusRing = platform.focusRing;

            resolveDecorations(node, parent);
            if (node->type == PrimitiveType::Text) walkSpans(node, platform.textScale);
            if (measuresText(node) && !YGNodeHasBaselineFunc(node->yoga)) {
                YGNodeSetBaselineFunc(node->yoga, textBaseline);
            }
        }

        void markAncestorsStaleBelow(PrimitiveNode *node) {
            for (PrimitiveNode *a = node; a->parent && !a->parent->styleStaleBelow; a = a->parent) {
                a->parent->styleStaleBelow = true;
            }
        }

        void walk(PrimitiveNode *node, const Paint *parent, bool stale, const PlatformStyle &platform) {
            if (!node) return;

            stale = stale || node->styleStale;
            if (!stale && !node->styleStaleBelow) return;

            node->styleStale = false;
            node->styleStaleBelow = false;
            if (stale) resolveNode(node, parent, platform);

            for (auto *c: node->children) walk(c, &node->paint, stale, platform);
        }
    }

    float fontSizeFrom(const LengthPercentage &spec, float parentFontSize) {
        return std::max(0.0f, spec.resolve(parentFontSize));
    }

    void orExplicitMask(PrimitiveNode *n, PaintBits bits) {
        if (n) n->paint.explicitMask |= bits;
    }

    void clearExplicitMask(PrimitiveNode *n, PaintBits bits) {
        if (n) n->paint.explicitMask &= ~bits;
    }

    void resolveInheritance(PrimitiveNode *root, const PlatformStyle &platform) {
        walk(root, nullptr, true, platform);
    }

    void resolveStaleInheritance(PrimitiveNode *root, const PlatformStyle &platform) {
        walk(root, nullptr, false, platform);
    }

    void markStyleStale(PrimitiveNode *node) {
        if (!node) return;

        node->styleStale = true;
        PrimitiveNode *owner = node->paint.text.spanOwner;
        if (owner) owner->styleStale = true;

        markAncestorsStaleBelow(owner ? owner : node);
    }
}
