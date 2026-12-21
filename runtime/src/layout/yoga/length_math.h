#ifndef CREACT_LAYOUT_YOGA_LENGTH_MATH_H
#define CREACT_LAYOUT_YOGA_LENGTH_MATH_H

#include "layout/yoga/length_expr.h"
#include "layout/yoga/length_units.h"

#include <optional>

namespace creact {
    struct CalcValue {
        bool isNumber = false;
        float number = 0.0f;
        LengthExpr expr;
    };

    CalcValue numberValue(float n);

    CalcValue lengthValue(LengthExpr e);

    CalcValue dimensionValue(float n, const CssLengthUnit &unit);

    LengthExpr linearExpr(const LengthTerms &t);

    std::optional<LengthExpr> asLength(CalcValue v);

    std::optional<CalcValue> addValues(CalcValue left, CalcValue right, float sign);

    std::optional<CalcValue> multiplyValues(CalcValue left, CalcValue right);

    std::optional<CalcValue> divideValues(CalcValue left, CalcValue right);
}

#endif
