#include "render/style/color.h"

#include "core/ascii.h"
#include "render/style/css_scan.h"
#include "render/style/named_colors.h"

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace creact {
    namespace {
        constexpr float kDarkTextAboveLuminance = 0.4f;

        float doubledHexDigit(int digit) {
            return float(digit * 17) / 255.0f;
        }

        std::optional<Color> parseShortHex(std::string_view hex) {
            int digits[4] = {0, 0, 0, 0xF};
            for (size_t i = 0; i < hex.size(); ++i) {
                digits[i] = hexDigitValue(hex[i]);
                if (digits[i] < 0) return std::nullopt;
            }

            return Color{
                doubledHexDigit(digits[0]), doubledHexDigit(digits[1]), doubledHexDigit(digits[2]),
                doubledHexDigit(digits[3])
            };
        }

        std::optional<Color> parseLongHex(std::string_view hex) {
            int bytes[4] = {0, 0, 0, 0xFF};
            for (size_t i = 0; i < hex.size() / 2; ++i) {
                const int high = hexDigitValue(hex[i * 2]);
                const int low = hexDigitValue(hex[i * 2 + 1]);
                if (high < 0 || low < 0) return std::nullopt;

                bytes[i] = (high << 4) | low;
            }

            return Color{bytes[0] / 255.0f, bytes[1] / 255.0f, bytes[2] / 255.0f, bytes[3] / 255.0f};
        }

        std::optional<Color> parseHex(std::string_view hex) {
            switch (hex.size()) {
                case 3:
                case 4: return parseShortHex(hex);
                case 6:
                case 8: return parseLongHex(hex);
                default: return std::nullopt;
            }
        }

        std::optional<std::string_view> functionArguments(std::string_view css, std::string_view name) {
            const bool named = css.size() > name.size() && cssIEquals(css.substr(0, name.size()), name);
            if (!named || css[name.size()] != '(' || css.back() != ')') return std::nullopt;

            return css.substr(name.size() + 1, css.size() - name.size() - 2);
        }

        std::optional<float> channel(CssScanner &scanner, float percentScale) {
            float value = 0.0f;
            if (!scanner.parseNumber(&value)) return std::nullopt;

            return scanner.eat('%') ? value / 100.0f * percentScale : value;
        }

        std::optional<float> alphaChannel(CssScanner &scanner) {
            if (!scanner.eat(',') && !scanner.eat('/')) return 1.0f;

            return channel(scanner, 1.0f);
        }

        float unitClamped(float value) {
            return std::clamp(value, 0.0f, 1.0f);
        }

        std::optional<Color> rgbFromArguments(std::string_view args) {
            CssScanner scanner(args);
            const std::optional<float> r = channel(scanner, 255.0f);
            scanner.eat(',');
            const std::optional<float> g = channel(scanner, 255.0f);
            scanner.eat(',');
            const std::optional<float> b = channel(scanner, 255.0f);
            const std::optional<float> a = alphaChannel(scanner);
            scanner.skipWS();
            if (!r || !g || !b || !a || !scanner.eof()) return std::nullopt;

            return Color{unitClamped(*r / 255.0f), unitClamped(*g / 255.0f), unitClamped(*b / 255.0f), unitClamped(*a)};
        }

        std::optional<Color> parseRgb(std::string_view css) {
            std::optional<std::string_view> args = functionArguments(css, "rgb");
            if (!args) args = functionArguments(css, "rgba");

            return args ? rgbFromArguments(*args) : std::nullopt;
        }

        std::optional<Color> parseNamed(std::string_view name) {
            const std::optional<uint32_t> rgba = namedColorRgba(name);

            return rgba ? std::optional<Color>(Color::fromHex(*rgba)) : std::nullopt;
        }

        float linearChannel(float c) {
            return c <= 0.04045f ? c / 12.92f : std::pow((c + 0.055f) / 1.055f, 2.4f);
        }

        float relativeLuminance(const Color &c) {
            return 0.2126f * linearChannel(c.r) + 0.7152f * linearChannel(c.g) + 0.0722f * linearChannel(c.b);
        }
    }

    bool prefersDarkText(const Color &background) {
        return relativeLuminance(background) > kDarkTextAboveLuminance;
    }

    Color textColorOn(const Color &background) {
        return prefersDarkText(background) ? Color{0, 0, 0, 1} : Color{1, 1, 1, 1};
    }

    Color Color::fromHex(uint32_t rgba) {
        return Color{
            ((rgba >> 24) & 0xFF) / 255.0f, ((rgba >> 16) & 0xFF) / 255.0f, ((rgba >> 8) & 0xFF) / 255.0f,
            (rgba & 0xFF) / 255.0f
        };
    }

    std::optional<Color> Color::parseCSS(std::string_view css) {
        const std::string_view text = trimAscii(css);
        if (text.starts_with('#')) return parseHex(text.substr(1));

        if (const std::optional<Color> rgb = parseRgb(text)) return rgb;

        return parseNamed(text);
    }
}
