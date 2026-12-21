#include "layout/yoga/style_values.h"

#include "core/ascii.h"
#include "core/strtod.h"
#include "layout/yoga/layout_warn.h"
#include "render/style/css_number.h"

#include <string>

namespace creact {
    namespace {
        std::optional<float> numberIn(std::string_view text) {
            const std::string s(trimAscii(text));
            char *end = nullptr;
            const double d = parseDecimal(s.c_str(), &end);
            if (end && end != s.c_str() && *end == '\0') return clampToFloat(d);

            return std::nullopt;
        }

        size_t skipSpaces(std::string_view text, size_t i) {
            while (i < text.size() && isAsciiSpace(text[i])) ++i;

            return i;
        }

        size_t wordEnd(std::string_view text, size_t i) {
            while (i < text.size() && !isAsciiSpace(text[i])) ++i;

            return i;
        }

        std::optional<float> ratioIn(std::string_view text) {
            const size_t slash = text.find('/');
            const std::optional<float> width = numberIn(text.substr(0, slash));
            if (slash == std::string_view::npos) return width;

            const std::optional<float> height = numberIn(text.substr(slash + 1));
            if (!width || !height || *height <= 0.0f) return std::nullopt;

            return *width / *height;
        }

        std::string_view withoutAuto(std::string_view text) {
            text = trimAscii(text);
            if (text.starts_with("auto")) return trimAscii(text.substr(4));

            if (text.ends_with("auto")) return trimAscii(text.substr(0, text.size() - 4));

            return text;
        }

        void warnUnreadableRatio(const std::string &value) {
            const std::string message = "aspectRatio: \"" + value +
                                        "\" is not a number or a width / height ratio, ignored";
            warnLayoutOnce("aspect-ratio:" + value, message.c_str());
        }
    }

    std::optional<float> numberOf(const PropValue &v) {
        if (const auto *d = std::get_if<double>(&v)) return clampToFloat(*d);

        if (const auto *s = std::get_if<std::string>(&v)) return numberIn(*s);

        return std::nullopt;
    }

    std::vector<std::string_view> wordsOf(const PropValue &v) {
        std::vector<std::string_view> words;
        const auto *s = std::get_if<std::string>(&v);
        if (!s) return words;

        const std::string_view text = *s;
        for (size_t start = skipSpaces(text, 0); start < text.size();) {
            const size_t end = wordEnd(text, start);
            words.push_back(text.substr(start, end - start));
            start = skipSpaces(text, end);
        }

        return words;
    }

    std::optional<float> flexFactorOf(const PropValue &v) {
        const std::optional<float> f = numberOf(v);
        if (f && *f >= 0.0f) return f;

        if (!std::holds_alternative<std::monostate>(v)) {
            warnLayoutOnce("flex-item-value",
                           "a flex/flexGrow/flexShrink value that is not a non-negative number is ignored");
        }

        return std::nullopt;
    }

    std::optional<float> aspectRatioOf(const PropValue &v) {
        const auto *s = std::get_if<std::string>(&v);
        if (!s) return numberOf(v);

        const std::string_view ratio = withoutAuto(*s);
        if (ratio.empty()) return std::nullopt;

        const std::optional<float> f = ratioIn(ratio);
        if (!f) warnUnreadableRatio(*s);

        return f;
    }
}
