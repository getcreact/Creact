#include "layout/fixed_hoisting.h"

#include "layout/fixed_position.h"
#include "render/primitive_node.h"

#include <yoga/Yoga.h>

#include <cstddef>

namespace creact {
    namespace {
        size_t yogaIndexAmongSiblings(const PrimitiveNode *parent, const PrimitiveNode *child) {
            size_t index = 0;
            for (const PrimitiveNode *c: parent->children) {
                if (c == child) break;

                if (c->yoga && YGNodeGetParent(c->yoga) == parent->yoga) ++index;
            }

            return index;
        }

        bool canHoldChildren(const PrimitiveNode *n) {
            return n->yoga && !YGNodeHasMeasureFunc(n->yoga);
        }

        void moveYogaNode(PrimitiveNode *c, PrimitiveNode *owner, size_t index) {
            if (YGNodeRef current = YGNodeGetParent(c->yoga)) YGNodeRemoveChild(current, c->yoga);

            YGNodeInsertChild(owner->yoga, c->yoga, index);
        }

        size_t yogaIndexWithin(const PrimitiveNode *owner, const PrimitiveNode *parent, const PrimitiveNode *child) {
            return owner == parent ? yogaIndexAmongSiblings(parent, child) : YGNodeGetChildCount(owner->yoga);
        }

        void syncFormsContainingBlock(PrimitiveNode *n, bool contains) {
            if (YGNodeGetAlwaysFormsContainingBlock(n->yoga) != contains) {
                YGNodeSetAlwaysFormsContainingBlock(n->yoga, contains);
            }
        }

        void placeYogaNodes(PrimitiveNode *n, PrimitiveNode *fixedContainer, bool hidden) {
            const bool hiddenBelow = hidden || n->layoutSpec.display == DisplayMode::None;
            for (PrimitiveNode *c: n->children) {
                if (!c->yoga) continue;

                const bool fixed = isFixedPosition(c) && !hiddenBelow;
                PrimitiveNode *owner = fixed ? fixedContainer : n;
                if (canHoldChildren(owner) && YGNodeGetParent(c->yoga) != owner->yoga) {
                    moveYogaNode(c, owner, yogaIndexWithin(owner, n, c));
                }

                const bool contains = isFixedContainingBlock(c);
                syncFormsContainingBlock(c, contains);
                placeYogaNodes(c, contains ? c : fixedContainer, hiddenBelow);
            }
        }
    }

    void hoistFixedYogaNodes(PrimitiveNode *root) {
        placeYogaNodes(root, root, false);
    }
}
