#ifndef CREACT_LAYOUT_SCROLL_AXIS_MOTION_H
#define CREACT_LAYOUT_SCROLL_AXIS_MOTION_H

#include "layout/scroll_state.h"

namespace creact {
    struct PrimitiveNode;

    struct AxisMotion {
        float &pos;
        float &velocity;
        ScrollAnimation &anim;
        bool &elastic;
        float maxScroll;
        float viewport;
    };

    AxisMotion axisMotionX(PrimitiveNode *n);

    AxisMotion axisMotionY(PrimitiveNode *n);
}

#endif
