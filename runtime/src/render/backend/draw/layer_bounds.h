#ifndef CREACT_RENDER_BACKEND_DRAW_LAYER_BOUNDS_H
#define CREACT_RENDER_BACKEND_DRAW_LAYER_BOUNDS_H

#include "render/affine.h"
#include "render/backend/draw/draw_buffers.h"
#include "render/backend/draw/draw_types.h"
#include "render/backend/draw/layer_groups.h"

#include <optional>

namespace creact {
    AffineBounds grownBounds(const AffineBounds &bounds, float by);

    std::optional<AffineBounds> groupBounds(const DrawBuffers &buffers, const LayerGroups::Group &group,
                                            const LayerEffect *effect);
}

#endif
