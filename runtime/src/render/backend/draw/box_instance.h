#ifndef CREACT_RENDER_BACKEND_DRAW_BOX_INSTANCE_H
#define CREACT_RENDER_BACKEND_DRAW_BOX_INSTANCE_H

#include "render/backend/draw/draw_instances.h"
#include "render/backend/draw/draw_types.h"
#include "render/style/color.h"

#include <array>

namespace creact {
    struct PrimitiveNode;

    using BoxRadii = std::array<float, 4>;

    constexpr float kBoxModeOuterShadow = 10.0f;
    constexpr float kBoxModeInsetShadow = 11.0f;
    constexpr float kBoxModeStyledBorder = 12.0f;
    constexpr float kBoxModeWaveLine = 13.0f;

    BoxInstance plainBox(float x, float y, float w, float h);

    BoxInstance filledBox(float x, float y, float w, float h, const Color &premultipliedFill, float radius = 0.0f);

    BoxInstance waveLineBox(float x, float y, float w, float h, const WaveLine &wave);

    void setFill(BoxInstance &box, const Color &premultipliedColor);

    void setBorderColor(BoxInstance &box, const Color &premultipliedColor);

    void setColor4(float (&dst)[4], const Color &color);

    void setRadii(BoxInstance &box, const BoxRadii &radii);

    void setGrownRadii(BoxInstance &box, const BoxRadii &radii, float grow);

    BoxRadii borderBoxRadii(const PrimitiveNode &node);
}

#endif
