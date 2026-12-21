#include "render/style/animation/easing_parser.h"

#include "core/ascii.h"
#include "diagnostics/log.h"
#include "render/style/animation/linear_stops.h"
#include "render/style/css_scan.h"

#include <cmath>
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace creact {
    namespace {
        struct NamedCurve {
            const char *name;
            double x1, y1, x2, y2;
        };

        constexpr NamedCurve kNamedCurves[] = {
            {"ease", 0.25, 0.1, 0.25, 1.0},
            {"ease-in", 0.42, 0.0, 1.0, 1.0},
            {"ease-out", 0.0, 0.0, 0.58, 1.0},
            {"ease-in-out", 0.42, 0.0, 0.58, 1.0},
        };

        struct StepKeyword {
            const char *name;
            StepPosition position;
        };

        constexpr StepKeyword kStepPositions[] = {
            {"jump-start", StepPosition::JumpStart}, {"start", StepPosition::JumpStart},
            {"jump-end", StepPosition::JumpEnd},     {"end", StepPosition::JumpEnd},
            {"jump-none", StepPosition::JumpNone},   {"jump-both", StepPosition::JumpBoth},
        };

        constexpr double kMaxStepCount = 1e6;

        bool isUnitInterval(double v) {
            return v >= 0.0 && v <= 1.0;
        }

        bool isKeywordChar(char c) {
            return isAsciiAlpha(c) || c == '-';
        }

        std::optional<Easing> parseBezierFunction(CssScanner &c) {
            double v[4] = {};
            for (int i = 0; i < 4; ++i) {
                if ((i > 0 && !c.eat(',')) || !c.parseNumber(&v[i])) return std::nullopt;
            }

            if (!c.eat(')') || !isUnitInterval(v[0]) || !isUnitInterval(v[2])) return std::nullopt;

            return Easing::cubicBezier(v[0], v[1], v[2], v[3]);
        }

        std::string_view readKeyword(CssScanner &c) {
            c.skipWS();
            const char *start = c.p;
            while (!c.eof() && isKeywordChar(*c.p)) ++c.p;

            return {start, static_cast<size_t>(c.p - start)};
        }

        std::optional<StepPosition> parseStepPosition(CssScanner &c) {
            const std::string_view word = readKeyword(c);
            for (const StepKeyword &k: kStepPositions) {
                if (cssIEquals(word, k.name)) return k.position;
            }

            return std::nullopt;
        }

        std::optional<int> parseStepCount(CssScanner &c) {
            double n = 0;
            if (!c.parseNumber(&n) || n != std::floor(n) || n < 1 || n > kMaxStepCount) return std::nullopt;

            return int(n);
        }

        std::optional<Easing> parseStepsFunction(CssScanner &c) {
            const std::optional<int> count = parseStepCount(c);
            if (!count) return std::nullopt;

            std::optional<StepPosition> position = StepPosition::JumpEnd;
            if (c.eat(',')) position = parseStepPosition(c);

            if (!position || !c.eat(')') || (*position == StepPosition::JumpNone && *count < 2)) return std::nullopt;

            return Easing::stepsOf(*count, *position);
        }

        std::optional<Easing> parseLinearFunction(CssScanner &c) {
            std::optional<std::vector<LinearStop>> points = parseLinearStops(c);
            if (!points) return std::nullopt;

            Easing e = Easing::linear();
            e.kind = EasingKind::LinearPoints;
            e.points = std::move(*points);

            return e;
        }

        std::optional<Easing> keywordEasing(std::string_view s) {
            if (cssIEquals(s, "linear")) return Easing::linear();

            if (cssIEquals(s, "step-start")) return Easing::stepsOf(1, StepPosition::JumpStart);

            if (cssIEquals(s, "step-end")) return Easing::stepsOf(1, StepPosition::JumpEnd);

            for (const NamedCurve &k: kNamedCurves) {
                if (cssIEquals(s, k.name)) return Easing::cubicBezier(k.x1, k.y1, k.x2, k.y2);
            }

            return std::nullopt;
        }

        std::string_view functionName(std::string_view s) {
            size_t n = 0;
            while (n < s.size() && isKeywordChar(s[n])) ++n;

            return n < s.size() && s[n] == '(' ? s.substr(0, n) : std::string_view{};
        }

        bool isEasingFunctionName(std::string_view name) {
            return cssIEquals(name, "cubic-bezier") || cssIEquals(name, "steps") || cssIEquals(name, "linear");
        }

        std::optional<Easing> parseFunctionArguments(std::string_view name, CssScanner &c) {
            if (cssIEquals(name, "cubic-bezier")) return parseBezierFunction(c);

            if (cssIEquals(name, "steps")) return parseStepsFunction(c);

            if (cssIEquals(name, "linear")) return parseLinearFunction(c);

            return std::nullopt;
        }

        std::optional<Easing> functionEasing(std::string_view s) {
            const std::string_view name = functionName(s);
            if (name.empty()) return std::nullopt;

            CssScanner c(s.substr(name.size() + 1));
            std::optional<Easing> e = parseFunctionArguments(name, c);
            c.skipWS();

            return c.eof() ? e : std::nullopt;
        }
    }

    bool looksLikeEasing(std::string_view s) {
        const std::string_view text = trimAscii(s);

        return keywordEasing(text) || isEasingFunctionName(functionName(text));
    }

    std::optional<Easing> parseEasing(std::string_view s) {
        const std::string_view text = trimAscii(s);
        if (std::optional<Easing> e = keywordEasing(text)) return e;

        return functionEasing(text);
    }

    Easing easingOrEase(std::string_view s, std::string_view warningPrefix) {
        if (std::optional<Easing> e = parseEasing(s)) return std::move(*e);

        const std::string text(trimAscii(s));
        diag::warnOnce(std::string(warningPrefix) + "easing:" + text, "creact: unsupported easing '%s', using 'ease'",
                       text.c_str());

        return Easing{};
    }
}
