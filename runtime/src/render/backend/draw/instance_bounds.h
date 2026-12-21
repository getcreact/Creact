#ifndef CREACT_RENDER_BACKEND_DRAW_INSTANCE_BOUNDS_H
#define CREACT_RENDER_BACKEND_DRAW_INSTANCE_BOUNDS_H

#include "render/affine.h"

#include <algorithm>

namespace creact {
    template<typename Instance>
    Affine2D instanceTransform(const Instance &inst) {
        return Affine2D{inst.tfm00, inst.tfm10, inst.tfm01, inst.tfm11, inst.tfmTx, inst.tfmTy};
    }

    template<typename Instance>
    void setInstanceTransform(Instance &inst, const Affine2D &m) {
        inst.tfm00 = m.a;
        inst.tfm01 = m.c;
        inst.tfm10 = m.b;
        inst.tfm11 = m.d;
        inst.tfmTx = m.tx;
        inst.tfmTy = m.ty;
    }

    template<typename Instance>
    AffineBounds instanceScreenBounds(const Instance &inst) {
        float e = 0.0f;
        if constexpr (requires { inst.blur; }) e = std::max(inst.blur, 0.0f) * 1.5f;

        return transformedBounds(instanceTransform(inst), inst.x - e, inst.y - e, inst.w + 2.0f * e, inst.h + 2.0f * e);
    }
}

#endif
