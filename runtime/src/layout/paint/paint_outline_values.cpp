#include "layout/paint/paint_outline_values.h"

#include "layout/paint/paint_values.h"
#include "render/style/css_number.h"
#include "render/style/css_parts.h"
#include "render/style/css_scan.h"

#include <string>

namespace creact {
    namespace {
        OutlineMode outlineStyleCode(BorderStyle style) {
            if (borderStyleHidesWidth(style)) return OutlineMode::None;

            return style == BorderStyle::Solid ? OutlineMode::Solid : OutlineMode::Other;
        }

        std::optional<float> widthKeyword(std::string_view s) {
            static constexpr CssKeyword<float> kWidths[] = {
                {"thin", 1.0f}, {"medium", kMediumOutlineWidth}, {"thick", 5.0f}
            };

            return cssKeyword<float>(s, kWidths);
        }

        std::optional<float> lengthOf(std::string_view s) {
            if (const std::optional<float> width = widthKeyword(s)) return width;

            CssScanner scan(s);
            float v = 0.0f;
            if (!scan.parseLengthPx(&v)) return std::nullopt;

            scan.skipWS();
            if (!scan.eof()) return std::nullopt;

            return v;
        }

        bool absorbOutlineColor(const std::string &part, OutlineParts &out) {
            if (out.colorSeen) return false;

            if (isCurrentColorKeyword(part)) out.color.reset();
            else if (const std::optional<Color> c = colorOf(PropValue{part})) out.color = c;
            else return false;

            out.colorSeen = true;

            return true;
        }

        bool absorbOutlinePart(const std::string &part, OutlineParts &out) {
            if (const std::optional<OutlineStyle> style = outlineStyleOf(part)) {
                out.style = *style;

                return true;
            }

            if (const std::optional<float> width = lengthOf(part); width && *width >= 0.0f) {
                out.width = *width;

                return true;
            }

            return absorbOutlineColor(part, out);
        }

        std::optional<OutlineParts> parseOutline(const std::string &text) {
            OutlineParts parts;
            CssScanner scan(text);
            CssToken token;
            while (scan.nextToken(&token)) {
                if (!absorbOutlinePart(token.str(), parts)) return std::nullopt;
            }

            return parts;
        }
    }

    std::optional<OutlineStyle> outlineStyleOf(std::string_view s) {
        if (cssIs(s, "auto")) return OutlineStyle{OutlineMode::Auto, BorderStyle::Solid};

        const std::optional<BorderStyle> style = parseBorderStyle(s);
        if (!style) return std::nullopt;

        return OutlineStyle{outlineStyleCode(*style), *style};
    }

    std::optional<float> outlineLengthOf(const PropValue &v) {
        if (const auto *d = std::get_if<double>(&v)) return clampToFloat(*d);

        const auto *s = std::get_if<std::string>(&v);

        return s ? lengthOf(*s) : std::nullopt;
    }

    std::optional<OutlineParts> outlineOf(const PropValue &v) {
        if (isReset(v)) return OutlineParts{};

        const auto *text = std::get_if<std::string>(&v);

        return text ? parseOutline(*text) : std::nullopt;
    }
}
