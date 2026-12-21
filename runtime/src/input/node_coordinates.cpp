#include "input/node_coordinates.h"

#include "layout/fixed_position.h"
#include "layout/scroll_extent.h"
#include "layout/sticky.h"
#include "render/node_transform.h"
#include "render/primitive_node.h"
#include "render/top_layer.h"

#include <optional>

namespace creact {
    namespace {
        bool isOrigin(Point2D p) {
            return p.x == 0.0f && p.y == 0.0f;
        }

        const PrimitiveNode *layoutContainer(const PrimitiveNode *node) {
            if (node->parent && isFixedPosition(node)) {
                const PrimitiveNode *containingBlock = fixedContainingBlock(node);

                return containingBlock && containingBlock->parent ? containingBlock : nullptr;
            }

            return node->parent;
        }

        Affine2D withoutScroll(const Affine2D &m, const PrimitiveNode *container) {
            const Point2D s = scrollOffsetOf(container);

            return isOrigin(s) ? m : m * Affine2D::translation(-s.x, -s.y);
        }

        Affine2D childToScreen(const Affine2D &containerToScreen, const PrimitiveNode *container,
                               const PrimitiveNode *child) {
            Affine2D m = withoutScroll(containerToScreen, container);
            const StickyOffset stick = stickyOffsetOf(child);
            if (stick.dx != 0.0f || stick.dy != 0.0f) m = m * Affine2D::translation(stick.dx, stick.dy);

            if (!child->paint.transform.isIdentity()) m = m * ownLayoutTransform(*child);

            return m;
        }

        bool placedInside(const PrimitiveNode *node, const PrimitiveNode *container) {
            return container && layoutContainer(node) == container && !inTopLayer(*node);
        }

        Point2D localPointVia(const PrimitiveNode *node, const Affine2D &toScreen, Point2D screen) {
            const std::optional<Affine2D> inverse = toScreen.inverse();
            const Point2D inBox = inverse ? inverse->apply(screen.x, screen.y) : screen;

            return Point2D{inBox.x - node->layout.x, inBox.y - node->layout.y};
        }
    }

    Point2D scrollOffsetOf(const PrimitiveNode *node) {
        return node && keepsScrollOffset(node) ? Point2D{node->layout.scrollX, node->layout.scrollY} : Point2D{};
    }

    Point2D ancestorScroll(const PrimitiveNode *node) {
        Point2D sum;
        for (const PrimitiveNode *a = node ? layoutContainer(node) : nullptr; a; a = layoutContainer(a)) {
            const Point2D s = scrollOffsetOf(a);
            sum.x += s.x;
            sum.y += s.y;
        }

        return sum;
    }

    Affine2D nodeToScreen(const PrimitiveNode *node) {
        Affine2D m;
        bool inTop = false;
        for (const PrimitiveNode *a = node; a; a = layoutContainer(a)) {
            if (a != node) {
                const Point2D s = scrollOffsetOf(a);
                if (!isOrigin(s)) m = Affine2D::translation(-s.x, -s.y) * m;
            }

            if (!inTop && !a->paint.transform.isIdentity()) m = ownLayoutTransform(*a) * m;

            const StickyOffset stick = stickyOffsetOf(a);
            if (stick.dx != 0.0f || stick.dy != 0.0f) m = Affine2D::translation(stick.dx, stick.dy) * m;

            inTop = inTop || inTopLayer(*a);
        }

        return m;
    }

    Point2D fixedLayoutPoint(const PrimitiveNode *fixed, Point2D screen) {
        const PrimitiveNode *containingBlock = layoutContainer(fixed);
        if (!containingBlock) return screen;

        const std::optional<Affine2D> inverse = withoutScroll(nodeToScreen(containingBlock), containingBlock).inverse();

        return inverse ? inverse->apply(screen.x, screen.y) : screen;
    }

    Point2D localPoint(const PrimitiveNode *node, Point2D screen) {
        if (!node) return Point2D{};

        return localPointVia(node, nodeToScreen(node), screen);
    }

    std::vector<Point2D> localPointsAlong(std::span<PrimitiveNode *const> path, Point2D screen) {
        std::vector<Point2D> points(path.size());
        Affine2D toScreen;
        for (size_t i = path.size(); i-- > 0;) {
            const PrimitiveNode *node = path[i];
            const PrimitiveNode *container = i + 1 < path.size() ? path[i + 1] : nullptr;
            toScreen = placedInside(node, container) ? childToScreen(toScreen, container, node) : nodeToScreen(node);
            points[i] = localPointVia(node, toScreen, screen);
        }

        return points;
    }

    Point2D localToScreen(const PrimitiveNode *node, Point2D local) {
        if (!node) return local;

        return nodeToScreen(node).apply(local.x + node->layout.x, local.y + node->layout.y);
    }

    ScreenRect screenBounds(const PrimitiveNode *node) {
        if (!node) return {};

        const AffineBounds b = transformedBounds(nodeToScreen(node), node->layout.x, node->layout.y, node->layout.w,
                                                 node->layout.h);

        return ScreenRect{b.x0, b.y0, b.x1 - b.x0, b.y1 - b.y0};
    }
}
