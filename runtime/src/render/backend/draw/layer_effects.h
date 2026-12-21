#ifndef CREACT_RENDER_BACKEND_DRAW_LAYER_EFFECTS_H
#define CREACT_RENDER_BACKEND_DRAW_LAYER_EFFECTS_H

#include "render/affine.h"
#include "render/backend/draw/draw_target.h"
#include "render/backend/draw/draw_types.h"
#include "render/backend/draw/layer_groups.h"
#include "render/primitive_node.h"

namespace creact {
    struct NodeEffects {
        FilterSpec filter;
        bool clipPath = false;
        BlendMode blend = BlendMode::Normal;
        bool overLayer = false;
        bool isolate = false;
        bool backdrop = false;
        bool dropShadow = false;

        bool needsLayer() const {
            return filter.active() || clipPath || blend != BlendMode::Normal || isolate || dropShadow;
        }

        DropShadowPaint dropShadowPaint() const {
            return dropShadow ? DropShadowPaint::FromLayer : DropShadowPaint::PerShape;
        }
    };

    struct EffectPlacement {
        float left = 0.0f;
        float top = 0.0f;
        Affine2D world;
        float opacity = 1.0f;
    };

    NodeEffects nodeEffects(const PrimitiveNode &node, const DrawSurface &surface, const LayerGroups &groups);

    LayerEffect groupEffect(const PrimitiveNode &node, const NodeEffects &fx, float opacity,
                            const EffectPlacement &placement, const Affine2D &drawTransform);

    void emitBackdrop(const PrimitiveNode &node, const EffectPlacement &placement, bool fromParent, DrawTarget target);
}

#endif
