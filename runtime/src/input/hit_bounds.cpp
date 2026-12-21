#include "input/hit_bounds.h"

#include "layout/fixed_position.h"
#include "layout/scroll_extent.h"
#include "render/node_handle.h"
#include "render/node_transform.h"
#include "render/primitive_node.h"
#include "render/top_layer.h"

#include <limits>

namespace creact {
    namespace {
        constexpr float kInfinity = std::numeric_limits<float>::infinity();
        constexpr float kSlack = 0.5f;
        constexpr AffineBounds kNowhere{kInfinity, kInfinity, -kInfinity, -kInfinity};
        constexpr AffineBounds kEverywhere{-kInfinity, -kInfinity, kInfinity, kInfinity};

        bool isNowhere(const AffineBounds &b) {
            return !(b.x0 <= b.x1 && b.y0 <= b.y1);
        }

        bool isEverywhere(const AffineBounds &b) {
            return b.x0 == -kInfinity;
        }

        bool placedOutsideParentSpace(const PrimitiveNode &child) {
            return child.layoutSpec.position == PositionMode::Sticky || (child.parent && isFixedPosition(&child));
        }

        AffineBounds boxOf(const PrimitiveNode &n) {
            const PrimitiveNode::Layout &box = n.layout;
            if (!(box.w > 0.0f && box.h > 0.0f)) return kNowhere;

            return AffineBounds{box.x, box.y, box.x + box.w, box.y + box.h};
        }

        AffineBounds clipOf(const PrimitiveNode &n) {
            const RoundedRect clip = overflowClipShape(n, n.layout.x, n.layout.y);

            return AffineBounds{clip.x, clip.y, clip.x + clip.w, clip.y + clip.h};
        }

        AffineBounds placedInParent(const PrimitiveNode &child, const AffineBounds &b) {
            if (isNowhere(b) || isEverywhere(b) || child.paint.transform.isIdentity()) return b;

            return transformedBounds(ownLayoutTransform(child), b.x0, b.y0, b.x1 - b.x0, b.y1 - b.y0);
        }

        AffineBounds visibleChildren(const PrimitiveNode &node, const AffineBounds &children) {
            if (!clipsChildren(node)) return children;

            if (keepsScrollOffset(&node)) return kNowhere;

            const AffineBounds kept = intersect(children, clipOf(node));

            return isNowhere(kept) ? kNowhere : kept;
        }

        bool contains(const AffineBounds &b, Point2D p) {
            return p.x >= b.x0 - kSlack && p.x <= b.x1 + kSlack && p.y >= b.y0 - kSlack && p.y <= b.y1 + kSlack;
        }
    }

    bool HitBoundsCache::mayContain(const PrimitiveNode &node, Point2D inNode) {
        return node.children.empty() || contains(subtreeOf(node), inNode);
    }

    const std::vector<PrimitiveNode *> &HitBoundsCache::topLayersOf(PrimitiveNode *root) {
        if (layersGeneration_ != generation_ || layersRoot_ != root) {
            layers_ = topLayerNodes(root);
            layersRoot_ = root;
            layersGeneration_ = generation_;
        }

        return layers_;
    }

    AffineBounds HitBoundsCache::subtreeOf(const PrimitiveNode &node) {
        if (node.children.empty()) return boxOf(node);

        if (const Slot &cached = slotOf(node); cached.node == &node && cached.generation == generation_) {
            return cached.bounds;
        }

        const AffineBounds children = childrenOf(node);
        const AffineBounds subtree = isEverywhere(children) ? kEverywhere
                                                            : unite(boxOf(node), visibleChildren(node, children));
        slotOf(node) = Slot{&node, generation_, subtree};

        return subtree;
    }

    HitBoundsCache::Slot &HitBoundsCache::slotOf(const PrimitiveNode &node) {
        const size_t index = nodeHandleIndex(node.handle);
        if (index >= slots_.size()) slots_.resize(index + 1);

        return slots_[index];
    }

    AffineBounds HitBoundsCache::childrenOf(const PrimitiveNode &node) {
        AffineBounds all = kNowhere;
        for (const PrimitiveNode *child: node.children) {
            if (!child || inTopLayer(*child)) continue;

            if (placedOutsideParentSpace(*child)) return kEverywhere;

            const AffineBounds b = placedInParent(*child, subtreeOf(*child));
            if (isEverywhere(b)) return kEverywhere;

            all = unite(all, b);
        }

        return all;
    }
}
