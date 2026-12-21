#ifndef CREACT_RENDER_CORNER_RADII_H
#define CREACT_RENDER_CORNER_RADII_H

#include <span>

namespace creact {
    void scaleCornerRadii(std::span<float, 4> radii, float w, float h);

    bool cornerRadiiContain(std::span<const float, 4> radii, float w, float h, float x, float y);
}

#endif
