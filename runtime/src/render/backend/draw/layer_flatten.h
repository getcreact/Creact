#ifndef CREACT_RENDER_BACKEND_DRAW_LAYER_FLATTEN_H
#define CREACT_RENDER_BACKEND_DRAW_LAYER_FLATTEN_H

#include "render/backend/draw/draw_buffers.h"
#include "render/backend/draw/layer_groups.h"

namespace creact {
    bool flattenable(const DrawBuffers &buffers, const LayerGroups::Group &group);

    void multiplyGroup(DrawBuffers &buffers, const LayerGroups::Group &group, float opacity);
}

#endif
