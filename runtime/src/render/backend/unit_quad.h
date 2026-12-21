#ifndef CREACT_RENDER_BACKEND_UNIT_QUAD_H
#define CREACT_RENDER_BACKEND_UNIT_QUAD_H

#include <cstdint>

namespace creact {
    struct UnitQuadVertex {
        float x, y;
    };

    inline constexpr UnitQuadVertex kUnitQuadVertices[4] = {{0.0f, 0.0f}, {1.0f, 0.0f}, {1.0f, 1.0f}, {0.0f, 1.0f}};

    inline constexpr uint16_t kUnitQuadIndices[6] = {0, 1, 2, 0, 2, 3};

    inline constexpr uint32_t kUnitQuadIndexCount = 6;
}

#endif
