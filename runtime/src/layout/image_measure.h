#ifndef CREACT_LAYOUT_IMAGE_MEASURE_H
#define CREACT_LAYOUT_IMAGE_MEASURE_H

#include <yoga/Yoga.h>

namespace creact {
    struct PrimitiveNode;

    YGSize fitIntrinsicSize(const PrimitiveNode &node, YGSize natural, float width, YGMeasureMode widthMode,
                            float height, YGMeasureMode heightMode);

    YGSize measureImage(const PrimitiveNode &node, float width, YGMeasureMode widthMode, float height,
                        YGMeasureMode heightMode);
}

#endif
