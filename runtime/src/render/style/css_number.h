#ifndef CREACT_RENDER_STYLE_CSS_NUMBER_H
#define CREACT_RENDER_STYLE_CSS_NUMBER_H

#include "core/strtod.h"

#include <cfloat>
#include <climits>
#include <cmath>

namespace creact {
    inline int clampToInt(double v) {
        if (std::isnan(v)) return 0;

        if (v >= static_cast<double>(INT_MAX)) return INT_MAX;

        if (v <= static_cast<double>(INT_MIN)) return INT_MIN;

        return static_cast<int>(v);
    }

    inline float clampToFloat(double v) {
        if (std::isnan(v)) return 0.0f;

        if (v >= static_cast<double>(FLT_MAX)) return FLT_MAX;

        if (v <= -static_cast<double>(FLT_MAX)) return -FLT_MAX;

        return static_cast<float>(v);
    }

    inline bool parseFloatPrefix(const char *text, const char **next, float *out) {
        char *ep = nullptr;
        const double d = parseDecimal(text, &ep);
        if (ep == text) return false;

        *out = clampToFloat(d);
        *next = ep;

        return true;
    }
}

#endif
