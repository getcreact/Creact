#ifndef CREACT_RENDER_STYLE_CSS_SCAN_H
#define CREACT_RENDER_STYLE_CSS_SCAN_H

#include "core/ascii.h"
#include "core/strtod.h"
#include "render/style/css_number.h"

#include <cmath>
#include <cstddef>
#include <cstring>
#include <string>
#include <string_view>

namespace creact {
    inline bool cssIEquals(std::string_view a, std::string_view lit) {
        return asciiIEquals(a, lit);
    }

    inline bool isCurrentColorKeyword(std::string_view s) {
        return cssIEquals(trimAscii(s), "currentcolor");
    }

    inline bool isAccentColorKeyword(std::string_view s) {
        return cssIEquals(s, "-creact-accent-color");
    }

    inline bool isAccentColorTextKeyword(std::string_view s) {
        return cssIEquals(s, "-creact-accent-color-text");
    }

    inline const char *cssFindTopComma(const char *p, const char *end) {
        int depth = 0;
        while (p < end) {
            const char c = *p;
            if (c == '(') ++depth;
            else if (c == ')') {
                if (depth > 0) --depth;
            } else if (c == ',' && depth == 0) return p;

            ++p;
        }

        return end;
    }

    struct CssToken {
        const char *begin = nullptr;
        const char *end = nullptr;

        size_t size() const { return static_cast<size_t>(end - begin); }

        bool empty() const { return end <= begin; }

        std::string str() const { return std::string(begin, size()); }
    };

    inline bool cssIEquals(const CssToken &t, const char *lit) {
        return cssIEquals({t.begin, t.size()}, lit);
    }

    struct CssScanner {
        const char *p;
        const char *end;
        const char *begin;

        explicit CssScanner(std::string_view text)
            : p(text.data()), end(text.data() + text.size()), begin(text.data()) {}

        bool eof() const { return p >= end; }

        size_t offset() const { return static_cast<size_t>(p - begin); }

        void skipWS() {
            while (!eof() && isAsciiSpace(*p)) ++p;
        }

        bool peek(char c) {
            skipWS();

            return !eof() && *p == c;
        }

        bool eat(char c) {
            skipWS();
            if (!eof() && *p == c) {
                ++p;

                return true;
            }

            return false;
        }

        bool matchI(const char *lit) {
            skipWS();
            const size_t n = std::strlen(lit);
            if (static_cast<size_t>(end - p) < n) return false;

            for (size_t i = 0; i < n; ++i) {
                if (asciiLower(p[i]) != asciiLower(lit[i])) return false;
            }
            p += n;

            return true;
        }

        bool parseNumber(double *out) {
            skipWS();
            const char *start = p;
            const char *q = numberSpanEnd(p, end, true);
            if (q == start) return false;

            const std::string text(start, static_cast<size_t>(q - start));
            char *endp = nullptr;
            const double v = parseDecimal(text.c_str(), &endp);
            if (endp == text.c_str()) return false;

            if (!std::isfinite(v)) return false;

            *out = v;
            p = q;

            return true;
        }

        bool parseNumber(float *out) {
            double d = 0;
            if (!parseNumber(&d)) return false;

            *out = clampToFloat(d);

            return true;
        }

        bool parseLengthPx(float *out) {
            if (!parseNumber(out)) return false;

            skipWS();
            const char *unitStart = p;
            while (!eof() && (isAsciiAlpha(*p) || *p == '%')) ++p;
            const size_t n = static_cast<size_t>(p - unitStart);

            return n == 0 || cssIEquals({unitStart, n}, "px");
        }

        bool nextToken(CssToken *out) {
            skipWS();
            if (eof()) return false;

            if (*p == ',') {
                ++p;
                skipWS();
            }

            if (eof()) return false;

            out->begin = p;
            int depth = 0;
            while (!eof()) {
                const char c = *p;
                if (c == '(') ++depth;
                else if (c == ')') {
                    if (depth > 0) --depth;
                } else if (depth == 0 && (isAsciiSpace(c) || c == ',')) break;

                ++p;
            }
            out->end = p;

            return !out->empty();
        }
    };
}

#endif
