#ifndef CREACT_LAYOUT_TEXT_MEASURE_H
#define CREACT_LAYOUT_TEXT_MEASURE_H

#include <yoga/Yoga.h>

namespace creact {
    YGSize measureTextOrImage(YGNodeConstRef node, float width, YGMeasureMode widthMode, float height,
                              YGMeasureMode heightMode);

    float textBaseline(YGNodeConstRef node, float width, float height);

    void noteTextDirtied(YGNodeConstRef node);
}

#endif
