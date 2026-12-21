#include "layout/yoga/length_expr.h"

#include <algorithm>
#include <vector>

namespace creact {
    namespace {
        template<class Pick>
        float foldArgs(const std::vector<LengthExpr> &args, const LengthContext &c, Pick pick) {
            if (args.empty()) return 0.0f;

            float v = args[0].eval(c);
            for (size_t i = 1; i < args.size(); ++i) v = pick(v, args[i].eval(c));

            return v;
        }

        float evalSum(const LengthExpr &e, const LengthContext &c) {
            float total = e.linear.eval(c);
            for (const LengthExpr &a: e.args) total += a.eval(c);

            return total;
        }

        float evalClamp(const std::vector<LengthExpr> &args, const LengthContext &c) {
            if (args.size() != 3) return 0.0f;

            const float lo = args[0].eval(c);

            return std::max(lo, std::min(args[1].eval(c), args[2].eval(c)));
        }

        float evalUnscaled(const LengthExpr &e, const LengthContext &c) {
            switch (e.kind) {
                case LengthExpr::Kind::Linear: return e.linear.eval(c);
                case LengthExpr::Kind::Sum: return evalSum(e, c);
                case LengthExpr::Kind::Min: return foldArgs(e.args, c, [](float a, float b) { return std::min(a, b); });
                case LengthExpr::Kind::Max: return foldArgs(e.args, c, [](float a, float b) { return std::max(a, b); });
                case LengthExpr::Kind::Clamp: return evalClamp(e.args, c);
            }

            return 0.0f;
        }
    }

    float LengthTerms::eval(const LengthContext &c) const {
        const float vwPx = c.viewportW / 100.0f;
        const float vhPx = c.viewportH / 100.0f;

        return px + percent * c.percentBase / 100.0f + vw * vwPx + vh * vhPx + vmin * std::min(vwPx, vhPx) +
               vmax * std::max(vwPx, vhPx);
    }

    float LengthExpr::eval(const LengthContext &c) const {
        if (isLinear()) return linear.eval(c);

        return evalUnscaled(*this, c) * scale;
    }
}
