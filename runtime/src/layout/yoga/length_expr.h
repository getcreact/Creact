#ifndef CREACT_LAYOUT_YOGA_LENGTH_EXPR_H
#define CREACT_LAYOUT_YOGA_LENGTH_EXPR_H

#include <cstdint>
#include <vector>

namespace creact {
    struct LengthContext {
        float percentBase = 0.0f;
        float viewportW = 0.0f;
        float viewportH = 0.0f;
    };

    struct LengthTerms {
        float px = 0.0f;
        float percent = 0.0f;
        float vw = 0.0f;
        float vh = 0.0f;
        float vmin = 0.0f;
        float vmax = 0.0f;

        float eval(const LengthContext &c) const;

        bool usesViewport() const { return vw != 0.0f || vh != 0.0f || vmin != 0.0f || vmax != 0.0f; }
    };

    struct LengthExpr {
        enum class Kind : uint8_t { Linear, Sum, Min, Max, Clamp };

        Kind kind = Kind::Linear;
        LengthTerms linear;
        float scale = 1.0f;
        std::vector<LengthExpr> args;

        float eval(const LengthContext &c) const;

        bool isLinear() const { return kind == Kind::Linear; }
    };
}

#endif
