#ifndef CREACT_LAYOUT_YOGA_LENGTH_UNITS_H
#define CREACT_LAYOUT_YOGA_LENGTH_UNITS_H

#include "layout/yoga/length_expr.h"

#include <string_view>

namespace creact {
    struct CssLengthUnit {
        std::string_view name;
        float LengthTerms::*field;
        float factor;
    };

    const CssLengthUnit *findLengthUnit(std::string_view name);
}

#endif
