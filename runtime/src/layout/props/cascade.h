#ifndef CREACT_LAYOUT_PROPS_CASCADE_H
#define CREACT_LAYOUT_PROPS_CASCADE_H

#include "render/primitive_node.h"

#include <string>
#include <vector>

namespace creact {
    class StyleTable;

    const PropValue *cascadedValue(const PrimitiveNode *node, const StyleTable *styles, const std::string &key);

    void applyKey(PrimitiveNode *node, const std::string &key, const PropValue &v);

    void applyCascadedKey(PrimitiveNode *node, const StyleTable *styles, const std::string &key);

    void applyInlineDiff(PrimitiveNode *node, const StyleTable *styles, const PropMap &diff);

    void applyClassNames(PrimitiveNode *node, const StyleTable *styles, const std::vector<std::string> &classNames);
}

#endif
