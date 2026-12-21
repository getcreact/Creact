#include "input/hit_test.h"

#include "input/hit_bounds.h"
#include "input/node_coordinates.h"
#include "layout/fixed_position.h"
#include "layout/sticky.h"
#include "layout/text_span_geometry.h"
#include "render/node_transform.h"
#include "render/paint_order.h"
#include "render/paint_queries.h"
#include "render/primitive_node.h"
#include "render/style/clip_path_geometry.h"
#include "render/top_layer.h"

#include <optional>
#include <vector>

namespace creact {
    namespace {
        std::optional<Point2D> untransformed(const PrimitiveNode *node, Point2D p) {
            if (node->paint.transform.isIdentity()) return p;

            const std::optional<Affine2D> inverse = ownLayoutTransform(*node).inverse();
            if (!inverse) return std::nullopt;

            return inverse->apply(p.x, p.y);
        }

        std::vector<PrimitiveNode *> childrenByZ(const std::vector<PrimitiveNode *> &children) {
            std::vector<PrimitiveNode *> sorted;
            sortedPaintOrder(children, sorted);

            return sorted;
        }

        struct Probe {
            Point2D screen;
            Point2D *hitPoint;
            HitBoundsCache *bounds;
            bool fixedNodes;
        };

        bool mayHit(const PrimitiveNode *node, Point2D inNode, const Probe &probe) {
            return !probe.bounds || probe.bounds->mayContain(*node, inNode);
        }

        PrimitiveNode *hitNode(PrimitiveNode *node, Point2D p, const Probe &probe);

        PrimitiveNode *hitTopmost(const std::vector<PrimitiveNode *> &children, Point2D p, const Probe &probe) {
            for (auto it = children.rbegin(); it != children.rend(); ++it) {
                if (*it && inTopLayer(**it)) continue;

                if (PrimitiveNode *hit = hitNode(*it, p, probe)) return hit;
            }

            return nullptr;
        }

        PrimitiveNode *hitOrdered(const std::vector<PrimitiveNode *> &children, Point2D p, const Probe &probe) {
            if (!anyBoxless(children) && inPaintOrder(children)) return hitTopmost(children, p, probe);

            return hitTopmost(childrenByZ(children), p, probe);
        }

        bool escapes(const PrimitiveNode *fixed, const PrimitiveNode *skipped) {
            const PrimitiveNode *containingBlock = fixedContainingBlock(fixed);
            for (const PrimitiveNode *ancestor = skipped->parent; ancestor; ancestor = ancestor->parent) {
                if (ancestor == containingBlock) return true;
            }

            return false;
        }

        PrimitiveNode *hitEscapingFixed(const PrimitiveNode *skipped, const PrimitiveNode *under, const Probe &probe);

        PrimitiveNode *hitEscapingFixedAmong(const PrimitiveNode *skipped, const std::vector<PrimitiveNode *> &ordered,
                                             const Probe &probe) {
            for (auto it = ordered.rbegin(); it != ordered.rend(); ++it) {
                PrimitiveNode *child = *it;
                if (!child || inTopLayer(*child)) continue;

                if (isFixedPosition(child)) {
                    if (!escapes(child, skipped)) continue;

                    if (PrimitiveNode *hit = hitNode(child, Point2D{}, probe)) return hit;

                    continue;
                }

                if (isFixedContainingBlock(child)) continue;

                if (PrimitiveNode *hit = hitEscapingFixed(skipped, child, probe)) return hit;
            }

            return nullptr;
        }

        PrimitiveNode *hitEscapingFixed(const PrimitiveNode *skipped, const PrimitiveNode *under, const Probe &probe) {
            if (!probe.fixedNodes) return nullptr;

            const std::vector<PrimitiveNode *> &children = under->children;
            if (inPaintOrder(children)) return hitEscapingFixedAmong(skipped, children, probe);

            return hitEscapingFixedAmong(skipped, childrenByZ(children), probe);
        }

        PrimitiveNode *hitChildren(const PrimitiveNode *node, Point2D inNode, const Probe &probe) {
            if (node->children.empty()) return nullptr;

            if (clipsChildren(*node) &&
                !roundedRectContains(overflowClipShape(*node, node->layout.x, node->layout.y), inNode.x, inNode.y)) {
                return hitEscapingFixed(node, node, probe);
            }

            const Point2D scroll = scrollOffsetOf(node);

            return hitOrdered(node->children, Point2D{inNode.x + scroll.x, inNode.y + scroll.y}, probe);
        }

        bool clippedOut(const PrimitiveNode *node, Point2D inNode) {
            const ClipPathSpec &clip = node->paint.filters().clipPath;

            return clip.kind != ClipPathKind::None &&
                   !clipPathContains(resolveClipPath(clip, node->layout.w, node->layout.h), inNode.x - node->layout.x,
                                     inNode.y - node->layout.y);
        }

        PrimitiveNode *hitNode(PrimitiveNode *node, Point2D p, const Probe &probe) {
            if (!node) return nullptr;

            if (node->parent && isFixedPosition(node)) {
                p = fixedLayoutPoint(node, probe.screen);
            } else {
                const StickyOffset stick = stickyOffsetOf(node);
                p.x -= stick.dx;
                p.y -= stick.dy;
            }

            const std::optional<Point2D> untransformedPoint = untransformed(node, p);
            if (!untransformedPoint) return nullptr;

            const Point2D inNode = *untransformedPoint;
            if (!mayHit(node, inNode, probe) || clippedOut(node, inNode)) return nullptr;

            if (PrimitiveNode *child = hitChildren(node, inNode, probe)) return child;

            if (node->pointerEventsNone || visibilityHidden(*node)) return nullptr;

            if (!roundedRectContains(borderBoxShape(*node, node->layout.x, node->layout.y), inNode.x, inNode.y)) {
                return nullptr;
            }

            if (probe.hitPoint) *probe.hitPoint = inNode;

            return node;
        }

        PrimitiveNode *hitWithTopLayer(PrimitiveNode *root, Point2D p, Point2D *hitPoint, HitBoundsCache *bounds) {
            const Probe probe{p, hitPoint, bounds, root && mayHoldFixedNodes(*root)};
            const std::vector<PrimitiveNode *> layers = bounds ? bounds->topLayersOf(root) : topLayerNodes(root);
            const PrimitiveNode *modal = topmostModal(layers);
            for (auto it = layers.rbegin(); it != layers.rend(); ++it) {
                PrimitiveNode *layer = *it;
                const Point2D scroll = ancestorScroll(layer);
                const Point2D inLayout{p.x + scroll.x, p.y + scroll.y};
                if (PrimitiveNode *hit = hitNode(layer, inLayout, probe)) return hit;

                if (layer != modal) continue;

                if (hitPoint) *hitPoint = untransformed(layer, inLayout).value_or(inLayout);

                return layer;
            }

            return hitNode(root, p, probe);
        }

        PrimitiveNode *hitTextSpan(PrimitiveNode *hit, float x, float y) {
            if (!hit || hit->type != PrimitiveType::Text || hit->paint.text.spans.empty()) return hit;

            const Point2D local = localPoint(hit, Point2D{x, y});
            PrimitiveNode *span = textSpanAt(*hit, local.x, local.y);

            return span ? span : hit;
        }
    }

    PrimitiveNode *hitTest(PrimitiveNode *root, float x, float y, HitBoundsCache *bounds) {
        return hitTextSpan(hitWithTopLayer(root, Point2D{x, y}, nullptr, bounds), x, y);
    }

    HitResult hitTestWithLocalPoint(PrimitiveNode *root, float x, float y) {
        Point2D hitPoint{};
        PrimitiveNode *hit = hitWithTopLayer(root, Point2D{x, y}, &hitPoint, nullptr);
        if (!hit) return {};

        if (PrimitiveNode *span = hitTextSpan(hit, x, y); span != hit) {
            const Point2D local = localPoint(span, Point2D{x, y});

            return HitResult{span, local.x, local.y};
        }

        return HitResult{hit, hitPoint.x - hit->layout.x, hitPoint.y - hit->layout.y};
    }
}
