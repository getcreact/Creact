#ifndef CREACT_LAYOUT_YOGA_PERCENT_BASE_H
#define CREACT_LAYOUT_YOGA_PERCENT_BASE_H

#include "layout/yoga/layout_size.h"
#include "render/primitive_node.h"

#include <yoga/Yoga.h>

namespace creact {
    LayoutSize percentBaseFor(YGNodeRef n, MixedLengthProp prop, LayoutSize viewport);
}

#endif
