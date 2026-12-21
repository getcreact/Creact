#ifndef CREACT_LAYOUT_ANIMATION_MOTION_SPECS_H
#define CREACT_LAYOUT_ANIMATION_MOTION_SPECS_H

#include <string_view>

namespace creact {
    struct PrimitiveNode;
    class StyleTable;

    bool isMotionSpecKey(std::string_view key);

    bool refreshMotionSpecs(PrimitiveNode *node, const StyleTable *styles);
}

#endif
