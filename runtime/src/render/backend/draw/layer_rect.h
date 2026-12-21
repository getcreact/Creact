#ifndef CREACT_RENDER_BACKEND_DRAW_LAYER_RECT_H
#define CREACT_RENDER_BACKEND_DRAW_LAYER_RECT_H

#include "render/backend/draw/draw_types.h"

namespace creact {
    constexpr int kLayerTargetStep = 64;

    struct LayerSpace {
        float scaleX = 1.0f;
        float scaleY = 1.0f;
        int width = 0;
        int height = 0;
        bool flipY = false;
    };

    int layerTargetExtent(int needed, int limit);

    LayerRect layerRectFor(const ClipRect &bounds, const LayerSpace &space);

    LayerRect fullLayerRect(const LayerSpace &space);

    LayerSpace layerSpaceFor(float viewportW, float viewportH, float scaleX, float scaleY, bool flipY = false);
}

#endif
