#ifndef CREACT_LAYOUT_YOGA_LAYOUT_DEFAULTS_H
#define CREACT_LAYOUT_YOGA_LAYOUT_DEFAULTS_H

#include "render/primitive_node.h"

#include <yoga/Yoga.h>

namespace creact {
    void useBrowserDefaults(YGConfigRef config);

    bool usesNativeDefaults(const PrimitiveNode *node);

    DisplayMode defaultDisplay(const PrimitiveNode *node);

    PositionMode defaultPosition(const PrimitiveNode *node);

    bool defaultsToBorderBox(const PrimitiveNode *node);

    WhiteSpaceMode defaultWhiteSpace(const PrimitiveNode *node);

    void applyLayoutDefaults(PrimitiveNode *node);
}

#endif
