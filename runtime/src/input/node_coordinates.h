#ifndef CREACT_INPUT_NODE_COORDINATES_H
#define CREACT_INPUT_NODE_COORDINATES_H

#include "render/affine.h"

#include <span>
#include <vector>

namespace creact {
    struct PrimitiveNode;

    struct ScreenRect {
        float x = 0.0f, y = 0.0f, w = 0.0f, h = 0.0f;
    };

    Point2D scrollOffsetOf(const PrimitiveNode *node);

    Point2D ancestorScroll(const PrimitiveNode *node);

    Affine2D nodeToScreen(const PrimitiveNode *node);

    Point2D fixedLayoutPoint(const PrimitiveNode *fixed, Point2D screen);

    Point2D localPoint(const PrimitiveNode *node, Point2D screen);

    std::vector<Point2D> localPointsAlong(std::span<PrimitiveNode *const> path, Point2D screen);

    Point2D localToScreen(const PrimitiveNode *node, Point2D local);

    ScreenRect screenBounds(const PrimitiveNode *node);
}

#endif
