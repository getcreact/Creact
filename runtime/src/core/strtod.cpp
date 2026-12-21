#include "core/strtod.h"

#include "core/ascii.h"

#include <cmath>

namespace creact {
    namespace {
        constexpr int kExponentSaturation = 100000;
        constexpr double kSignificantFraction = 1e18;

        bool consumeNegativeSign(const char *&p) {
            if (*p == '-') {
                ++p;

                return true;
            }

            if (*p == '+') ++p;

            return false;
        }

        bool accumulateInteger(const char *&p, double *value) {
            bool any = false;
            while (isAsciiDigit(*p)) {
                *value = *value * 10.0 + (*p - '0');
                ++p;
                any = true;
            }

            return any;
        }

        void appendFractionDigit(char digit, double *fraction, double *divisor) {
            if (*fraction >= kSignificantFraction) return;

            *fraction = *fraction * 10.0 + (digit - '0');
            *divisor *= 10.0;
        }

        bool accumulateFraction(const char *&p, double *fraction, double *divisor) {
            if (*p != '.') return false;

            ++p;
            bool any = false;
            while (isAsciiDigit(*p)) {
                appendFractionDigit(*p, fraction, divisor);
                ++p;
                any = true;
            }

            return any;
        }

        double applyExponent(const char *&p, double value) {
            if (*p != 'e' && *p != 'E') return value;

            const char *expStart = p++;
            const bool negative = consumeNegativeSign(p);
            int exponent = 0;
            bool any = false;
            while (isAsciiDigit(*p)) {
                if (exponent < kExponentSaturation) exponent = exponent * 10 + (*p - '0');

                ++p;
                any = true;
            }

            if (!any) {
                p = expStart;

                return value;
            }

            if (value == 0.0) return value;

            return negative ? value / std::pow(10.0, exponent) : value * std::pow(10.0, exponent);
        }
    }

    const char *numberSpanEnd(const char *begin, const char *end, bool allowPlusSign) {
        const char *q = begin;
        if (q < end && (*q == '-' || (allowPlusSign && *q == '+'))) ++q;

        const char *digitsStart = q;
        while (q < end && isAsciiDigit(*q)) ++q;
        bool anyDigit = q != digitsStart;
        if (q < end && *q == '.') {
            const char *fractionStart = ++q;
            while (q < end && isAsciiDigit(*q)) ++q;
            anyDigit = anyDigit || q != fractionStart;
        }

        if (!anyDigit) return begin;

        if (q < end && (*q == 'e' || *q == 'E')) {
            const char *e = q + 1;
            if (e < end && (*e == '+' || *e == '-')) ++e;

            if (e < end && isAsciiDigit(*e)) {
                while (e < end && isAsciiDigit(*e)) ++e;
                q = e;
            }
        }

        return q;
    }

    double parseDecimal(const char *p, char **endp) {
        if (!p) {
            if (endp) *endp = nullptr;

            return 0.0;
        }

        const char *start = p;
        while (isAsciiSpace(*p)) ++p;

        const bool negative = consumeNegativeSign(p);
        double intPart = 0.0;
        double fracPart = 0.0;
        double fracDiv = 1.0;
        const bool intDigits = accumulateInteger(p, &intPart);
        const bool fracDigits = accumulateFraction(p, &fracPart, &fracDiv);
        if (!intDigits && !fracDigits) {
            if (endp) *endp = const_cast<char *>(start);

            return 0.0;
        }

        const double value = applyExponent(p, intPart + (fracPart / fracDiv));
        if (endp) *endp = const_cast<char *>(p);

        return negative ? -value : value;
    }
}
