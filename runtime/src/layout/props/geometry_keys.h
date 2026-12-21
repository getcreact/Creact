#ifndef CREACT_LAYOUT_PROPS_GEOMETRY_KEYS_H
#define CREACT_LAYOUT_PROPS_GEOMETRY_KEYS_H

#include <string_view>

namespace creact {
    bool changesGeometry(std::string_view key, bool hasOutOfFlowNodes);
}

#endif
