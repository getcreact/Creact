#include "render/style/transform_args.h"

#include "core/ascii.h"
#include "render/style/css_angle.h"
#include "render/style/css_scan.h"
#include "render/style/length_percentage.h"

#include <cstddef>

namespace creact {
    namespace {
        bool isArgSeparator(char ch) {
            return isAsciiSpace(ch) || ch == ',';
        }

        bool endsArg(char ch, int depth) {
            return depth == 0 && (ch == ')' || isArgSeparator(ch));
        }

        size_t argEnd(std::string_view text, size_t start) {
            size_t i = start;
            int depth = 0;
            while (i < text.size() && !endsArg(text[i], depth)) {
                if (text[i] == '(') ++depth;
                else if (text[i] == ')') --depth;

                ++i;
            }

            return i;
        }

        bool consumedAll(CssScanner &scanner) {
            scanner.skipWS();

            return scanner.eof();
        }
    }

    std::optional<TransformArgs> splitTransformArgs(std::string_view text, std::span<std::string_view> storage) {
        size_t count = 0;
        size_t i = 0;
        while (i < text.size()) {
            while (i < text.size() && isArgSeparator(text[i])) ++i;
            if (i >= text.size()) break;

            const size_t end = argEnd(text, i);
            if (end == i || count == storage.size()) return std::nullopt;

            storage[count++] = text.substr(i, end - i);
            i = end;
        }

        return storage.first(count);
    }

    std::optional<float> transformNumberArg(std::string_view arg) {
        CssScanner scanner(arg);
        float value = 0.0f;
        if (!scanner.parseNumber(&value) || !consumedAll(scanner)) return std::nullopt;

        return value;
    }

    std::optional<float> transformScaleArg(std::string_view arg) {
        CssScanner scanner(arg);
        float value = 0.0f;
        if (!scanner.parseNumber(&value)) return std::nullopt;

        const bool percent = !scanner.eof() && *scanner.p == '%';
        if (percent) ++scanner.p;

        if (!consumedAll(scanner)) return std::nullopt;

        return percent ? value / 100.0f : value;
    }

    std::optional<float> transformAngleArg(std::string_view arg) {
        CssScanner scanner(arg);
        float value = 0.0f;
        if (!scanner.parseNumber(&value)) return std::nullopt;

        const char *unitStart = scanner.p;
        while (!scanner.eof() && isAsciiAlpha(*scanner.p)) ++scanner.p;
        const std::string_view unit(unitStart, size_t(scanner.p - unitStart));
        if (!consumedAll(scanner)) return std::nullopt;

        return cssAngleToRadians(unit, value);
    }

    bool isZeroLengthArg(std::string_view arg) {
        return parseLengthPercentage(arg) == LengthPercentage{};
    }

    bool isNoneOrBlank(std::string_view text) {
        const std::string_view trimmed = trimAscii(text);

        return trimmed.empty() || cssIEquals(trimmed, "none");
    }
}
