#include "render/svg/svg_markup.h"

#include "core/ascii.h"
#include "render/style/css_number.h"

#include <algorithm>
#include <string>

namespace creact {
    namespace {
        constexpr std::string_view kSvgOpen = "<svg";

        struct ViewBox {
            float width = 0.0f;
            float height = 0.0f;
        };

        bool endsTagName(char c) {
            return isAsciiSpace(c) || c == '>' || c == '/';
        }

        std::string_view tagBody(std::string_view markup, size_t start) {
            char quote = 0;
            for (size_t i = start; i < markup.size(); ++i) {
                const char c = markup[i];
                if (quote) {
                    if (c == quote) quote = 0;
                } else if (c == '"' || c == '\'') {
                    quote = c;
                } else if (c == '>') {
                    return markup.substr(start, i - start);
                }
            }

            return {};
        }

        std::string_view rootTag(std::string_view markup) {
            for (size_t at = markup.find(kSvgOpen); at != std::string_view::npos; at = markup.find(kSvgOpen, at + 1)) {
                const size_t after = at + kSvgOpen.size();
                if (after < markup.size() && endsTagName(markup[after])) return tagBody(markup, after);
            }

            return {};
        }

        bool isNameChar(char c) {
            return !isAsciiSpace(c) && c != '=' && c != '>' && c != '/' && c != '"' && c != '\'';
        }

        size_t skipSpaces(std::string_view s, size_t i) {
            while (i < s.size() && isAsciiSpace(s[i])) ++i;

            return i;
        }

        size_t valueEnd(std::string_view tag, size_t start) {
            while (start < tag.size() && !isAsciiSpace(tag[start])) ++start;

            return start;
        }

        std::string_view attributeValue(std::string_view tag, std::string_view name) {
            size_t i = 0;
            while (i < tag.size()) {
                i = skipSpaces(tag, i);
                const size_t nameStart = i;
                while (i < tag.size() && isNameChar(tag[i])) ++i;
                const std::string_view attrName = tag.substr(nameStart, i - nameStart);
                if (attrName.empty()) {
                    ++i;
                    continue;
                }

                i = skipSpaces(tag, i);
                if (i >= tag.size() || tag[i] != '=') continue;

                i = skipSpaces(tag, i + 1);
                if (i >= tag.size()) break;

                const char quote = tag[i];
                const bool quoted = quote == '"' || quote == '\'';
                const size_t start = quoted ? i + 1 : i;
                const size_t end = quoted ? std::min(tag.find(quote, start), tag.size()) : valueEnd(tag, start);
                i = quoted ? end + 1 : end;
                if (attrName == name) return tag.substr(start, end - start);
            }

            return {};
        }

        float pixelLength(std::string_view value) {
            const std::string text(value);
            const char *next = nullptr;
            float v = 0.0f;
            if (!parseFloatPrefix(text.c_str(), &next, &v) || !(v > 0.0f)) return 0.0f;

            const std::string_view rest(next);
            const std::string_view unit = rest.substr(0, valueEnd(rest, 0));
            if (skipSpaces(rest, unit.size()) < rest.size()) return 0.0f;

            return unit.empty() || unit == "px" ? v : 0.0f;
        }

        ViewBox parseViewBox(std::string_view value) {
            const std::string text(value);
            float numbers[4] = {0, 0, 0, 0};
            const char *p = text.c_str();
            for (float &n: numbers) {
                while (*p && (isAsciiSpace(*p) || *p == ',')) ++p;
                const char *next = nullptr;
                if (!parseFloatPrefix(p, &next, &n)) return {};

                p = next;
            }

            if (!(numbers[2] > 0.0f) || !(numbers[3] > 0.0f)) return {};

            return ViewBox{numbers[2], numbers[3]};
        }

        float alignment(std::string_view token) {
            if (token == "Min") return 0.0f;
            if (token == "Max") return 1.0f;

            return 0.5f;
        }

        bool isAlignToken(std::string_view token) {
            return token.size() == 8 && token[0] == 'x' && token[4] == 'Y';
        }

        void applyFitToken(std::string_view token, SvgFit &fit) {
            if (token == "none") {
                fit.stretch = true;
            } else if (token == "slice") {
                fit.slice = true;
            } else if (isAlignToken(token)) {
                fit.alignX = alignment(token.substr(1, 3));
                fit.alignY = alignment(token.substr(5, 3));
            }
        }
    }

    SvgIntrinsicSize svgIntrinsicSize(std::string_view markup) {
        const std::string_view tag = rootTag(markup);
        if (tag.empty()) return {};

        const float w = pixelLength(attributeValue(tag, "width"));
        const float h = pixelLength(attributeValue(tag, "height"));
        if (w > 0.0f && h > 0.0f) return SvgIntrinsicSize{w, h};

        const ViewBox vb = parseViewBox(attributeValue(tag, "viewBox"));
        if (vb.width <= 0.0f) return SvgIntrinsicSize{w, h};
        if (w > 0.0f) return SvgIntrinsicSize{w, w * vb.height / vb.width};
        if (h > 0.0f) return SvgIntrinsicSize{h * vb.width / vb.height, h};

        return SvgIntrinsicSize{vb.width, vb.height};
    }

    SvgFit svgFit(std::string_view markup) {
        SvgFit fit;
        const std::string_view value = attributeValue(rootTag(markup), "preserveAspectRatio");
        size_t i = 0;
        while (i < value.size()) {
            i = skipSpaces(value, i);
            const size_t end = valueEnd(value, i);
            applyFitToken(value.substr(i, end - i), fit);
            i = end;
        }

        return fit;
    }
}
