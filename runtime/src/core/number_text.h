#ifndef CREACT_CORE_NUMBER_TEXT_H
#define CREACT_CORE_NUMBER_TEXT_H

#include <clocale>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <span>
#include <string>

namespace creact {
    inline void replaceLocaleDecimalPoint(std::string &text, size_t from) {
        const char *point = std::localeconv()->decimal_point;
        if (!point || std::strcmp(point, ".") == 0) return;

        const size_t at = text.find(point, from);
        if (at != std::string::npos) text.replace(at, std::strlen(point), ".");
    }

    inline void appendNumberText(std::string &out, double value) {
        char buf[32];
        const int n = std::snprintf(buf, sizeof(buf), "%.9g", value);
        if (n <= 0) return;

        const size_t start = out.size();
        out.append(buf, size_t(n));
        replaceLocaleDecimalPoint(out, start);
    }

    inline std::string joinNumbers(std::span<const double> values) {
        std::string joined;
        joined.reserve(values.size() * 12);
        for (size_t i = 0; i < values.size(); ++i) {
            if (i) joined.push_back(' ');

            appendNumberText(joined, values[i]);
        }

        return joined;
    }
}

#endif
