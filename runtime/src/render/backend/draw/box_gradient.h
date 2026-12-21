#ifndef CREACT_RENDER_BACKEND_DRAW_BOX_GRADIENT_H
#define CREACT_RENDER_BACKEND_DRAW_BOX_GRADIENT_H

#include "render/backend/draw/draw_instances.h"
#include "render/backend/draw/draw_types.h"
#include "render/style/gradient/gradient_resolve.h"

namespace creact {
    bool fitsInstanceGradient(const ResolvedGradient &gradient);

    void setGradient(BoxInstance &box, const ResolvedGradient &gradient, float opacity);

    GradientUniforms gradientTable(const ResolvedGradient &gradient, float opacity);
}

#endif
