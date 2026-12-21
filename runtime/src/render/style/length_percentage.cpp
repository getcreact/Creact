#include "render/style/length_percentage.h"

#include "render/style/css_scan.h"

namespace creact {
    namespace {
        bool parseTerm(CssScanner &c, float sign, LengthPercentage *acc) {
            float n = 0.0f;
            if (!c.parseNumber(&n)) return false;

            if (!c.eof() && *c.p == '%') {
                ++c.p;
                acc->percent += sign * n;

                return true;
            }

            const char *unitStart = c.p;
            while (!c.eof() && isAsciiAlpha(*c.p)) ++c.p;
            const size_t unitLen = static_cast<size_t>(c.p - unitStart);
            if (unitLen != 0 && !cssIEquals({unitStart, unitLen}, "px")) return false;

            acc->px += sign * n;

            return true;
        }

        bool readSpacedSign(CssScanner &c, float *sign) {
            if (c.eof() || !isAsciiSpace(*c.p)) return false;

            c.skipWS();
            if (c.eof() || (*c.p != '+' && *c.p != '-')) return false;

            *sign = *c.p == '-' ? -1.0f : 1.0f;
            ++c.p;

            return !c.eof() && isAsciiSpace(*c.p);
        }

        bool parseCalcSum(CssScanner &c, LengthPercentage *acc) {
            if (!parseTerm(c, 1.0f, acc)) return false;

            for (;;) {
                const char *beforeSign = c.p;
                float sign = 1.0f;
                if (!readSpacedSign(c, &sign)) {
                    c.p = beforeSign;

                    return c.eat(')');
                }

                if (!parseTerm(c, sign, acc)) return false;
            }
        }
    }

    std::optional<LengthPercentage> parseLengthPercentage(std::string_view s) {
        CssScanner c(s);
        LengthPercentage acc;
        const bool ok = c.matchI("calc(") ? parseCalcSum(c, &acc) : parseTerm(c, 1.0f, &acc);
        c.skipWS();
        if (!ok || !c.eof()) return std::nullopt;

        return acc;
    }
}
