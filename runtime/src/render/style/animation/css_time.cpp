#include "render/style/animation/css_time.h"

#include "core/ascii.h"
#include "render/style/css_scan.h"

#include <algorithm>
#include <cstddef>
#include <string_view>

namespace creact {
    namespace {
        bool endsWithUnit(std::string_view s, std::string_view unit) {
            return s.size() >= unit.size() && cssIEquals(s.substr(s.size() - unit.size()), unit);
        }

        size_t unitLength(std::string_view s) {
            if (endsWithUnit(s, "ms")) return 2;

            return endsWithUnit(s, "s") ? 1 : 0;
        }

        std::string_view withoutSign(std::string_view s) {
            if (!s.empty() && (s.front() == '-' || s.front() == '+')) s.remove_prefix(1);

            return s;
        }

        bool isDecimalNumber(std::string_view s) {
            const bool onlyDigitsAndDots = std::ranges::all_of(s, [](char c) { return isAsciiDigit(c) || c == '.'; });

            return onlyDigitsAndDots && std::ranges::count(s, '.') <= 1 && std::ranges::any_of(s, isAsciiDigit);
        }
    }

    bool isTimeToken(std::string_view s) {
        const size_t unit = unitLength(s);
        if (unit == 0) return false;

        return isDecimalNumber(withoutSign(s.substr(0, s.size() - unit)));
    }

    double parseTime(std::string_view s) {
        CssScanner c(s);
        double v = 0;
        if (!c.parseNumber(&v)) return 0;

        c.skipWS();
        const std::string_view unit(c.p, static_cast<size_t>(c.end - c.p));

        return cssIEquals(unit, "s") ? v * 1000.0 : v;
    }
}
