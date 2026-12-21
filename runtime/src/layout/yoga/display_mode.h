#ifndef CREACT_LAYOUT_YOGA_DISPLAY_MODE_H
#define CREACT_LAYOUT_YOGA_DISPLAY_MODE_H

#include "render/primitive_node.h"

#include <string_view>

namespace creact {
    DisplayMode parseDisplayMode(std::string_view s);

    PositionMode parsePositionMode(std::string_view s);

    bool isInlineLevel(DisplayMode d);

    bool isBlockFlow(DisplayMode d);

    bool isGrid(DisplayMode d);

    bool isFlexContainer(DisplayMode d);

    bool isOutOfFlow(PositionMode p);

    bool isInFlow(const PrimitiveNode *n);
}

#endif
