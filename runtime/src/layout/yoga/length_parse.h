#ifndef CREACT_LAYOUT_YOGA_LENGTH_PARSE_H
#define CREACT_LAYOUT_YOGA_LENGTH_PARSE_H

#include "layout/yoga/length_expr.h"

#include <optional>
#include <string_view>

namespace creact {
    std::optional<LengthExpr> parseLengthExpr(std::string_view s);
}

#endif
