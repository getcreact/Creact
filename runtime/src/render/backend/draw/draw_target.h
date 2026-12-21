#ifndef CREACT_RENDER_BACKEND_DRAW_DRAW_TARGET_H
#define CREACT_RENDER_BACKEND_DRAW_DRAW_TARGET_H

#include "render/affine.h"
#include "render/backend/draw/draw_buffers.h"

namespace creact {
    struct DrawFeatures {
        bool layers = true;
        bool layerFlipV = false;
        bool effects = true;
        bool uniformGradients = true;
    };

    struct DrawSurface {
        DrawFeatures features;
        float width = 0.0f;
        float height = 0.0f;

        bool hasViewport() const { return width > 0.0f && height > 0.0f; }

        bool canLayer() const { return features.layers && hasViewport(); }

        bool canApplyEffects() const { return canLayer() && features.effects; }

        AffineBounds viewportRect() const {
            if (hasViewport()) return AffineBounds{0.0f, 0.0f, width, height};

            constexpr float kHuge = 1.0e30f;

            return AffineBounds{-kHuge, -kHuge, kHuge, kHuge};
        }
    };

    struct DrawTarget {
        DrawBuffers &buffers;
        const DrawSurface &surface;
    };
}

#endif
