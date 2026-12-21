#include "layout/paint/paint_values.h"

#include "core/strtod.h"
#include "diagnostics/log.h"
#include "render/font_weight.h"
#include "render/style/css_number.h"
#include "render/style/css_scan.h"
#include "render/style/paint_effects.h"

#include <algorithm>
#include <optional>
#include <string>
#include <string_view>

namespace creact {
    namespace {
        constexpr int kMinFontWeight = 1;
        constexpr int kMaxFontWeight = 1000;

        bool isListSeparator(char c) {
            return c == ' ' || c == '\t' || c == ',' || c == '\n' || c == '\r';
        }

        std::optional<CornerRadius> parseCornerToken(std::string_view token) {
            CssScanner scan(token);
            float v = 0.0f;
            if (!scan.parseNumber(&v) || v < 0.0f) return std::nullopt;

            const std::string_view unit = token.substr(scan.offset());
            const bool percent = unit == "%";
            if (!percent && !unit.empty() && !cssIEquals(unit, "px")) return std::nullopt;

            return CornerRadius{v, percent};
        }

        void warnEllipticRadii() {
            diag::warnOnce("border-radius-elliptic", "creact: elliptical border-radius (\"a / b\") draws circular "
                                                     "corners from the radii before the slash");
        }

        int clampFontWeight(double w) {
            return std::clamp(clampToInt(w), kMinFontWeight, kMaxFontWeight);
        }

        std::optional<int> fontWeightKeyword(const std::string &s) {
            if (s == "normal") return kFontWeightNormal;

            if (s == "bold") return kFontWeightBold;

            return std::nullopt;
        }

        std::optional<int> fontWeightNumber(const std::string &s) {
            char *ep = nullptr;
            const double d = parseDecimal(s.c_str(), &ep);
            if (ep == s.c_str() || *ep != '\0') return std::nullopt;

            return clampFontWeight(d);
        }

        LineHeightValue lineHeightWithSuffix(float number, std::string_view suffix) {
            if (suffix.empty() || cssIEquals(suffix, "em")) return {LineHeightUnit::Multiplier, number};

            if (suffix == "%") return {LineHeightUnit::Multiplier, number / 100.0f};

            return {LineHeightUnit::Px, number};
        }
    }

    std::optional<Color> colorOf(const PropValue &v) {
        if (const auto *c = std::get_if<Color>(&v)) return *c;

        const auto *s = std::get_if<std::string>(&v);

        return s ? Color::parseCSS(*s) : std::nullopt;
    }

    int parseNumberList(const std::string &s, float (&out)[4]) {
        int n = 0;
        const char *p = s.c_str();
        const char *end = p + s.size();
        while (p < end && n < 4) {
            while (p < end && isListSeparator(*p)) ++p;
            if (p >= end) break;

            const char *next = p;
            if (!parseFloatPrefix(p, &next, &out[n])) break;

            ++n;
            p = next;
            while (p < end && !isListSeparator(*p)) ++p;
        }

        return n;
    }

    int parseCornerList(const std::string &s, CornerRadius (&out)[4]) {
        const size_t slash = s.find('/');
        if (slash != std::string::npos) warnEllipticRadii();

        CssScanner scan(std::string_view(s).substr(0, slash));
        CssToken token;
        int n = 0;
        while (scan.nextToken(&token)) {
            const std::optional<CornerRadius> corner = n < 4 ? parseCornerToken({token.begin, token.size()})
                                                             : std::nullopt;
            if (!corner) return 0;

            out[n++] = *corner;
        }

        return n;
    }

    std::optional<int> parseFontWeight(const PropValue &v) {
        if (const auto *d = std::get_if<double>(&v)) return clampFontWeight(*d);

        const auto *s = std::get_if<std::string>(&v);
        if (!s) return std::nullopt;

        if (const std::optional<int> keyword = fontWeightKeyword(*s)) return keyword;

        return fontWeightNumber(*s);
    }

    std::optional<LineHeightValue> parseLineHeight(const std::string &s) {
        if (s == "normal") return LineHeightValue{};

        const char *ep = nullptr;
        float f = 0.0f;
        if (!parseFloatPrefix(s.c_str(), &ep, &f)) return std::nullopt;

        return lineHeightWithSuffix(f, ep);
    }

    void warnRejectedValue(const char *key, const PropValue &v) {
        const auto *s = std::get_if<std::string>(&v);
        if (s && !s->empty()) warnPaintValue(key, *s);
    }

    void setCurrentColorBit(PrimitiveNode::Paint &p, PrimitiveNode::Paint::CurrentColor bit, bool on) {
        p.currentColorMask = on ? p.currentColorMask | bit : p.currentColorMask & ~bit;
    }
}
