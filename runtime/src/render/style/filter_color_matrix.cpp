#include "render/style/filter_color_matrix.h"

#include "core/ascii.h"
#include "render/style/css_angle.h"
#include "render/style/css_parts.h"

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace creact {
    namespace {
        using Rgb3x3 = std::array<float, 9>;

        constexpr Rgb3x3 kGrayscale = {0.2126f, 0.7152f, 0.0722f, 0.2126f, 0.7152f, 0.0722f, 0.2126f, 0.7152f, 0.0722f};
        constexpr Rgb3x3 kSepia = {0.393f, 0.769f, 0.189f, 0.349f, 0.686f, 0.168f, 0.272f, 0.534f, 0.131f};
        constexpr Rgb3x3 kDesaturate = {0.213f, 0.715f, 0.072f, 0.213f, 0.715f, 0.072f, 0.213f, 0.715f, 0.072f};

        std::optional<float> amount(std::string_view args) {
            const std::string_view text = trimAscii(args);
            if (text.empty()) return 1.0f;

            CssScanner scanner(text);
            float value = 0.0f;
            if (!scanner.parseNumber(&value)) return std::nullopt;

            const bool percent = scanner.eat('%');
            scanner.skipWS();
            if (!scanner.eof() || value < 0.0f) return std::nullopt;

            return percent ? value / 100.0f : value;
        }

        ColorMatrix withRgb3x3(const Rgb3x3 &k) {
            ColorMatrix m = kIdentityColorMatrix;
            for (size_t r = 0; r < 3; ++r) {
                for (size_t c = 0; c < 3; ++c) m[r * 5 + c] = k[r * 3 + c];
            }

            return m;
        }

        bool isDiagonal(size_t index) {
            return index % 4 == 0;
        }

        ColorMatrix towardIdentity(const Rgb3x3 &base, float s) {
            Rgb3x3 k;
            for (size_t i = 0; i < k.size(); ++i) k[i] = base[i] + s * ((isDiagonal(i) ? 1.0f : 0.0f) - base[i]);

            return withRgb3x3(k);
        }

        ColorMatrix hueRotation(float degrees) {
            const float c = std::cos(degrees * kPi / 180.0f);
            const float s = std::sin(degrees * kPi / 180.0f);

            return withRgb3x3(
                {0.213f + c * 0.787f - s * 0.213f, 0.715f - c * 0.715f - s * 0.715f, 0.072f - c * 0.072f + s * 0.928f,
                 0.213f - c * 0.213f + s * 0.143f, 0.715f + c * 0.285f + s * 0.140f, 0.072f - c * 0.072f - s * 0.283f,
                 0.213f - c * 0.213f - s * 0.787f, 0.715f - c * 0.715f + s * 0.715f, 0.072f + c * 0.928f + s * 0.072f});
        }

        ColorMatrix linearChannels(float scale, float offset) {
            ColorMatrix m = kIdentityColorMatrix;
            for (size_t i = 0; i < 3; ++i) {
                m[i * 5 + i] = scale;
                m[i * 5 + 4] = offset;
            }

            return m;
        }

        ColorMatrix opacityMatrix(float alpha) {
            ColorMatrix m = kIdentityColorMatrix;
            m[18] = alpha;

            return m;
        }

        std::optional<ColorMatrix> hueRotateMatrix(std::string_view args) {
            const std::optional<float> angle = trimAscii(args).empty() ? 0.0f : cssAngle(args);
            if (!angle) return std::nullopt;

            return hueRotation(*angle);
        }

        std::optional<ColorMatrix> amountMatrix(std::string_view name, float a) {
            const float unit = std::min(a, 1.0f);
            if (name == "grayscale") return towardIdentity(kGrayscale, 1.0f - unit);

            if (name == "sepia") return towardIdentity(kSepia, 1.0f - unit);

            if (name == "saturate") return towardIdentity(kDesaturate, a);

            if (name == "invert") return linearChannels(1.0f - 2.0f * unit, unit);

            if (name == "opacity") return opacityMatrix(unit);

            if (name == "brightness") return linearChannels(a, 0.0f);

            if (name == "contrast") return linearChannels(a, 0.5f - 0.5f * a);

            return std::nullopt;
        }
    }

    std::optional<ColorMatrix> filterColorMatrix(std::string_view name, std::string_view args) {
        if (name == "hue-rotate") return hueRotateMatrix(args);

        const std::optional<float> a = amount(args);

        return a ? amountMatrix(name, *a) : std::nullopt;
    }

    ColorMatrix composeColorMatrices(const ColorMatrix &first, const ColorMatrix &then) {
        ColorMatrix out;
        for (size_t r = 0; r < 4; ++r) {
            for (size_t c = 0; c < 5; ++c) {
                float v = c == 4 ? then[r * 5 + 4] : 0.0f;
                for (size_t k = 0; k < 4; ++k) v += then[r * 5 + k] * first[k * 5 + c];
                out[r * 5 + c] = v;
            }
        }

        return out;
    }

    bool isIdentityColorMatrix(const ColorMatrix &m) {
        for (size_t i = 0; i < m.size(); ++i) {
            if (std::fabs(m[i] - kIdentityColorMatrix[i]) > 1e-5f) return false;
        }

        return true;
    }
}
