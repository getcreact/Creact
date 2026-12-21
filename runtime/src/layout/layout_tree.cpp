#include "layout/layout.h"

#include "diagnostics/log.h"
#include "layout/inheritance.h"
#include "layout/layout_impl.h"
#include "layout/scroll_anchor.h"
#include "layout/yoga/flow.h"
#include "render/primitive_node.h"

#include <yoga/Yoga.h>

#include <algorithm>

namespace creact {
    namespace {
        bool acceptsChildren(const PrimitiveNode *parent) {
            return !parent->yoga || !YGNodeHasMeasureFunc(parent->yoga);
        }

        bool isYogaChildOf(const PrimitiveNode *child, const PrimitiveNode *parent) {
            return child->yoga && parent->yoga && YGNodeGetParent(child->yoga) == parent->yoga;
        }

        size_t yogaIndexAt(const PrimitiveNode *parent, size_t childIndex) {
            size_t index = 0;
            for (size_t i = 0; i < childIndex; ++i) {
                if (isYogaChildOf(parent->children[i], parent)) ++index;
            }

            return index;
        }

        void unlink(PrimitiveNode *parent, PrimitiveNode *child) {
            forgetScrollAnchor(child);
            auto &cs = parent->children;
            std::erase(cs, child);
            if (child->yoga) {
                if (YGNodeRef yogaParent = YGNodeGetParent(child->yoga)) YGNodeRemoveChild(yogaParent, child->yoga);
            }

            if (child->parent == parent) child->parent = nullptr;

            resolveAfterRemoval(parent, child);
        }

        size_t insertChild(PrimitiveNode *parent, PrimitiveNode *child, PrimitiveNode *before) {
            auto &cs = parent->children;
            const auto it = before ? std::find(cs.begin(), cs.end(), before) : cs.end();
            const size_t index = static_cast<size_t>(it - cs.begin());
            cs.insert(it, child);

            return index;
        }

        size_t yogaInsertIndex(const PrimitiveNode *parent, size_t childIndex) {
            const bool appended = childIndex + 1 == parent->children.size();

            return appended ? YGNodeGetChildCount(parent->yoga) : yogaIndexAt(parent, childIndex);
        }

        void linkAt(PrimitiveNode *parent, PrimitiveNode *child, PrimitiveNode *before) {
            if (child->parent) unlink(child->parent, child);

            const size_t index = insertChild(parent, child, before);
            child->parent = parent;
            markStyleStale(child);
            if (!acceptsChildren(parent)) {
                CREACT_LOG_ERROR("layout: a %s node cannot hold children, so the child is kept but not laid out",
                                 primitiveTypeToString(parent->type));

                return;
            }

            if (parent->yoga && child->yoga) {
                YGNodeInsertChild(parent->yoga, child->yoga, yogaInsertIndex(parent, index));
            }

            resolveAfterTreeChange(parent, child);
        }
    }

    void Layout::appendChild(PrimitiveNode *parent, PrimitiveNode *child) {
        if (!parent || !child || parent == child) return;

        linkAt(parent, child, nullptr);
        impl_->markGeometryStale();
    }

    void Layout::insertBefore(PrimitiveNode *parent, PrimitiveNode *child, PrimitiveNode *before) {
        if (!parent || !child || !before || parent == child || child == before) return;

        linkAt(parent, child, before);
        impl_->markGeometryStale();
    }

    void Layout::removeChild(PrimitiveNode *parent, PrimitiveNode *child) {
        if (!parent || !child) return;

        unlink(parent, child);
        impl_->markGeometryStale();
    }
}
