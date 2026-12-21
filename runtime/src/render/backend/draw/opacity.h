#ifndef CREACT_RENDER_BACKEND_DRAW_OPACITY_H
#define CREACT_RENDER_BACKEND_DRAW_OPACITY_H

#include "render/primitive_node.h"

#include <algorithm>

namespace creact {
    inline float clampedOpacity(const PrimitiveNode::Paint &p) {
        return std::clamp(p.opacity, 0.0f, 1.0f);
    }

    inline Color premultiplied(const Color &c, float opacity) {
        const float a = c.a * opacity;

        return Color{c.r * a, c.g * a, c.b * a, a};
    }

    inline Color premultipliedShadow(const ShadowSpec &sh, float opacity) {
        return Color{sh.r * opacity, sh.g * opacity, sh.b * opacity, sh.a * opacity};
    }
}

#endif
