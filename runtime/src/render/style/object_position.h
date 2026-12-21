#ifndef CREACT_RENDER_STYLE_OBJECT_POSITION_H
#define CREACT_RENDER_STYLE_OBJECT_POSITION_H

#include "render/style/length_percentage.h"

#include <cstdint>
#include <span>
#include <string_view>

namespace creact {
    enum class ObjectFit : uint8_t { Fill = 0, Contain, Cover, None, ScaleDown };

    bool parseObjectPosition(std::string_view value, LengthPercentage *x, LengthPercentage *y);

    bool parseObjectPosition(std::span<const std::string_view> words, LengthPercentage *x, LengthPercentage *y);

    struct FittedRect {
        float x = 0, y = 0, w = 0, h = 0;
    };

    FittedRect fitObject(ObjectFit fit, LengthPercentage posX, LengthPercentage posY, float boxW, float boxH,
                         float naturalW, float naturalH);
}

#endif
