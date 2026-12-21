#include "layout/scroll_axis_motion.h"

#include "layout/scroll_extent.h"
#include "render/primitive_node.h"

namespace creact {
    AxisMotion axisMotionX(PrimitiveNode *n) {
        ScrollMotion &m = n->scroll.editMotion();

        return AxisMotion{n->layout.scrollX, n->layout.scrollVelocityX, m.animX,
                          m.elasticX,        maxProgrammaticScrollX(n), n->layout.w};
    }

    AxisMotion axisMotionY(PrimitiveNode *n) {
        ScrollMotion &m = n->scroll.editMotion();

        return AxisMotion{n->layout.scrollY, n->layout.scrollVelocity,  m.animY,
                          m.elasticY,        maxProgrammaticScrollY(n), n->layout.h};
    }
}
