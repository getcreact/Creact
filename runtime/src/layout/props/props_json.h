#ifndef CREACT_LAYOUT_PROPS_PROPS_JSON_H
#define CREACT_LAYOUT_PROPS_PROPS_JSON_H

#include "render/primitive_node.h"

#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace creact {
    struct DecodedProps {
        PropMap props;
        std::vector<std::string> classNames;
        bool hasClassNames = false;
    };

    std::optional<DecodedProps> decodePropsJson(std::string_view json, std::string *error = nullptr);
}

#endif
