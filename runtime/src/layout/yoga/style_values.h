#ifndef CREACT_LAYOUT_YOGA_STYLE_VALUES_H
#define CREACT_LAYOUT_YOGA_STYLE_VALUES_H

#include "render/primitive_node.h"

#include <optional>
#include <string_view>
#include <vector>

namespace creact {
    std::optional<float> numberOf(const PropValue &v);

    std::vector<std::string_view> wordsOf(const PropValue &v);

    std::optional<float> flexFactorOf(const PropValue &v);

    std::optional<float> aspectRatioOf(const PropValue &v);
}

#endif
