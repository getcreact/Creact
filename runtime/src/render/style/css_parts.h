#ifndef CREACT_RENDER_STYLE_CSS_PARTS_H
#define CREACT_RENDER_STYLE_CSS_PARTS_H

#include "core/ascii.h"
#include "render/style/css_angle.h"
#include "render/style/css_scan.h"

#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace creact {
    inline bool cssIs(std::string_view s, const char *keyword) {
        s = trimAscii(s);

        return cssIEquals(s, keyword);
    }

    template<typename E>
    using CssKeyword = std::pair<const char *, E>;

    template<typename E>
    std::optional<E> cssKeyword(std::string_view s, std::span<const CssKeyword<E>> keywords) {
        for (const auto &[name, value]: keywords) {
            if (cssIs(s, name)) return value;
        }

        return std::nullopt;
    }

    inline std::vector<std::string_view> cssSplitTop(std::string_view s, char sep = 0) {
        std::vector<std::string_view> out;
        size_t start = 0;
        int depth = 0;
        const auto flush = [&](size_t end) {
            if (end > start || sep) out.push_back(s.substr(start, end - start));
        };
        for (size_t i = 0; i < s.size(); ++i) {
            const char c = s[i];
            if (c == '(') ++depth;
            else if (c == ')') --depth;
            if (depth != 0 || !(sep ? c == sep : isBlank(c))) continue;

            flush(i);
            start = i + 1;
        }

        if (start < s.size() || (sep && !out.empty())) flush(s.size());

        return out;
    }

    struct CssFunction {
        std::string_view name;
        std::string_view args;
    };

    inline std::optional<CssFunction> cssFunction(std::string_view part) {
        const size_t open = part.find('(');
        const size_t close = part.rfind(')');
        if (open == std::string_view::npos || close == std::string_view::npos || close < open) return std::nullopt;

        return CssFunction{trimAscii(part.substr(0, open)), part.substr(open + 1, close - open - 1)};
    }

    inline std::optional<float> cssAngle(std::string_view text) {
        text = trimAscii(text);
        CssScanner sc(text);
        float v = 0.0f;
        if (!sc.parseNumber(&v)) return std::nullopt;

        const char *unit = sc.p;
        while (!sc.eof() && isAsciiAlpha(*sc.p)) ++sc.p;
        const size_t unitLen = static_cast<size_t>(sc.p - unit);
        if (!sc.eof()) return std::nullopt;

        if (unitLen == 0 && v != 0.0f) return std::nullopt;

        return cssAngleToDegrees({unit, unitLen}, v);
    }

    template<typename T>
    void expandSides(std::span<const T> v, T (&out)[4]) {
        out[0] = v[0];
        out[1] = v.size() > 1 ? v[1] : v[0];
        out[2] = v.size() > 2 ? v[2] : v[0];
        out[3] = v.size() > 3 ? v[3] : out[1];
    }
}

#endif
