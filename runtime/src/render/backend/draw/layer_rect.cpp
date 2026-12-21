#include "render/backend/draw/layer_rect.h"

#include <algorithm>
#include <cmath>

namespace creact {
    namespace {
        int clampedPixel(float device, int low, int high) {
            if (!std::isfinite(device)) return low;

            return int(std::clamp(device, float(low), float(high)));
        }

        int evenBelow(int pixel) {
            return pixel & ~1;
        }

        int flippedExtent(int y, int extent, int limit) {
            if (extent < limit && ((y + extent - limit) & 1)) return extent + 1;

            return extent;
        }
    }

    int layerTargetExtent(int needed, int limit) {
        if (needed <= 0) return 0;

        const int stepped = (needed + kLayerTargetStep - 1) / kLayerTargetStep * kLayerTargetStep;

        return std::max(needed, std::min(stepped, limit));
    }

    LayerRect layerRectFor(const ClipRect &bounds, const LayerSpace &space) {
        const int x0 = evenBelow(clampedPixel(std::floor(bounds.x * space.scaleX), 0, space.width));
        const int y0 = evenBelow(clampedPixel(std::floor(bounds.y * space.scaleY), 0, space.height));
        const int x1 = clampedPixel(std::ceil((bounds.x + bounds.w) * space.scaleX), x0, space.width);
        const int y1 = clampedPixel(std::ceil((bounds.y + bounds.h) * space.scaleY), y0, space.height);
        LayerRect rect;
        rect.x = x0;
        rect.y = y0;
        rect.w = x1 - x0;
        rect.h = y1 - y0;
        rect.targetW = layerTargetExtent(rect.w, space.width);
        rect.targetH = layerTargetExtent(rect.h, space.height);
        if (space.flipY && rect.h > 0) rect.targetH = flippedExtent(rect.y, rect.targetH, space.height);

        return rect;
    }

    LayerRect fullLayerRect(const LayerSpace &space) {
        LayerRect rect;
        rect.w = rect.targetW = std::max(space.width, 0);
        rect.h = rect.targetH = std::max(space.height, 0);

        return rect;
    }

    LayerSpace layerSpaceFor(float viewportW, float viewportH, float scaleX, float scaleY, bool flipY) {
        const float sx = scaleX > 0.0f ? scaleX : 1.0f;
        const float sy = scaleY > 0.0f ? scaleY : sx;

        return LayerSpace{
            sx, sy, int(std::lround(std::max(viewportW, 0.0f) * sx)), int(std::lround(std::max(viewportH, 0.0f) * sy)),
            flipY
        };
    }
}
