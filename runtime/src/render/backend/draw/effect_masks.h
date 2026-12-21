#ifndef CREACT_RENDER_BACKEND_DRAW_EFFECT_MASKS_H
#define CREACT_RENDER_BACKEND_DRAW_EFFECT_MASKS_H

#include "render/affine.h"
#include "render/backend/draw/draw_types.h"

namespace creact {
    struct PrimitiveNode;

    EffectMask boxMask(const PrimitiveNode &node, const Affine2D &drawTransform, float left, float top);

    EffectMask clipPathMask(const PrimitiveNode &node, const Affine2D &drawTransform, float left, float top);
}

#endif
