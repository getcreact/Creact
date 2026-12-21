#include "layout/fixed_position.h"

#include "layout/layout_context.h"
#include "render/primitive_node.h"

#include <yoga/Yoga.h>

namespace creact {
    namespace {
        bool isAncestor(const PrimitiveNode *a, const PrimitiveNode *node) {
            for (const PrimitiveNode *p = node->parent; p; p = p->parent) {
                if (p == a) return true;
            }

            return false;
        }

        bool hasTransform(const PrimitiveNode *node) {
            const TransformParts &t = node->paint.transformParts();

            return !node->paint.transform.isIdentity() || !t.transform.empty() || t.hasTranslate || t.hasRotate ||
                   t.hasScale;
        }

        bool hasFilter(const PrimitiveNode *node) {
            const FilterEffects &filters = node->paint.filters();

            return filters.effectiveFilter().active() || filters.backdrop.active();
        }

        const PrimitiveNode *hoistingAncestor(const PrimitiveNode *node) {
            const YGNodeRef yogaParent = node->yoga ? YGNodeGetParent(node->yoga) : nullptr;
            if (!yogaParent) return nullptr;

            const auto *box = static_cast<const PrimitiveNode *>(YGNodeGetContext(yogaParent));

            return box && isAncestor(box, node) ? box : nullptr;
        }
    }

    bool isFixedPosition(const PrimitiveNode *node) {
        return node && node->layoutSpec.position == PositionMode::Fixed;
    }

    bool isFixedContainingBlock(const PrimitiveNode *node) {
        if (!node) return false;

        if (!node->parent || hasTransform(node)) return true;

        if (node->layoutSpec.containLayout || node->layoutSpec.containPaint) return true;

        return hasFilter(node);
    }

    const PrimitiveNode *fixedContainingBlock(const PrimitiveNode *node) {
        if (!isFixedPosition(node) || !node->parent) return nullptr;

        if (const PrimitiveNode *box = hoistingAncestor(node)) return box;

        const PrimitiveNode *a = node->parent;
        while (a->parent && !isFixedContainingBlock(a)) a = a->parent;

        return a;
    }

    bool mayHoldFixedNodes(const PrimitiveNode &node) {
        const LayoutContext *context = layoutContextOf(node.yoga);

        return !context || context->features.fixedNodes != 0;
    }
}
