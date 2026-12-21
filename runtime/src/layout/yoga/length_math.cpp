#include "layout/yoga/length_math.h"

#include <utility>
#include <vector>

namespace creact {
    namespace {
        constexpr float LengthTerms::*kTermFields[] = {
            &LengthTerms::px, &LengthTerms::percent, &LengthTerms::vw,
            &LengthTerms::vh, &LengthTerms::vmin,    &LengthTerms::vmax,
        };

        LengthTerms addTerms(const LengthTerms &a, const LengthTerms &b, float sign) {
            LengthTerms t;
            for (const auto field: kTermFields) t.*field = a.*field + sign * b.*field;

            return t;
        }

        LengthExpr scaled(LengthExpr e, float k) {
            if (e.isLinear()) e.linear = addTerms(LengthTerms{}, e.linear, k);
            else e.scale *= k;

            return e;
        }

        bool flattensIntoSum(const LengthExpr &piece) {
            return piece.isLinear() || (piece.kind == LengthExpr::Kind::Sum && piece.scale == 1.0f);
        }

        void absorbIntoSum(LengthExpr &sum, LengthExpr piece) {
            if (!flattensIntoSum(piece)) {
                sum.args.push_back(std::move(piece));

                return;
            }

            sum.linear = addTerms(sum.linear, piece.linear, 1.0f);
            for (LengthExpr &arg: piece.args) sum.args.push_back(std::move(arg));
        }

        LengthExpr summed(LengthExpr a, LengthExpr b, float sign) {
            if (a.isLinear() && b.isLinear()) return linearExpr(addTerms(a.linear, b.linear, sign));

            LengthExpr sum{.kind = LengthExpr::Kind::Sum};
            absorbIntoSum(sum, std::move(a));
            absorbIntoSum(sum, scaled(std::move(b), sign));

            return sum;
        }
    }

    CalcValue numberValue(float n) {
        return {.isNumber = true, .number = n};
    }

    CalcValue lengthValue(LengthExpr e) {
        return {.expr = std::move(e)};
    }

    LengthExpr linearExpr(const LengthTerms &t) {
        return {.linear = t};
    }

    CalcValue dimensionValue(float n, const CssLengthUnit &unit) {
        LengthTerms t;
        t.*unit.field = n * unit.factor;

        return lengthValue(linearExpr(t));
    }

    std::optional<LengthExpr> asLength(CalcValue v) {
        if (!v.isNumber) return std::move(v.expr);

        if (v.number != 0.0f) return std::nullopt;

        return LengthExpr{};
    }

    std::optional<CalcValue> addValues(CalcValue left, CalcValue right, float sign) {
        if (left.isNumber && right.isNumber) return numberValue(left.number + sign * right.number);

        std::optional<LengthExpr> a = asLength(std::move(left));
        std::optional<LengthExpr> b = asLength(std::move(right));
        if (!a || !b) return std::nullopt;

        return lengthValue(summed(std::move(*a), std::move(*b), sign));
    }

    std::optional<CalcValue> multiplyValues(CalcValue left, CalcValue right) {
        if (left.isNumber && right.isNumber) return numberValue(left.number * right.number);

        if (left.isNumber) return lengthValue(scaled(std::move(right.expr), left.number));

        if (right.isNumber) return lengthValue(scaled(std::move(left.expr), right.number));

        return std::nullopt;
    }

    std::optional<CalcValue> divideValues(CalcValue left, CalcValue right) {
        if (!right.isNumber || right.number == 0.0f) return std::nullopt;

        if (left.isNumber) return numberValue(left.number / right.number);

        return lengthValue(scaled(std::move(left.expr), 1.0f / right.number));
    }
}
