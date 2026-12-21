#ifndef CREACT_LAYOUT_YOGA_STYLE_TO_YOGA_H
#define CREACT_LAYOUT_YOGA_STYLE_TO_YOGA_H

#include "render/primitive_node.h"

#include <string_view>

namespace creact {
    void applyStyleKey(PrimitiveNode *node, std::string_view key, const PropValue &value);

    bool isStyleKey(std::string_view key);
}

#endif
