#include "render/backend/text/composite_modes.h"

#include <algorithm>
#include <cmath>

namespace creact {
    namespace {
        struct Rgb {
            float r = 0.0f, g = 0.0f, b = 0.0f;
        };

        LayerPixel scaled(const LayerPixel &p, float k) {
            return LayerPixel{p.r * k, p.g * k, p.b * k, p.a * k};
        }

        LayerPixel sum(const LayerPixel &x, const LayerPixel &y) {
            return LayerPixel{x.r + y.r, x.g + y.g, x.b + y.b, x.a + y.a};
        }

        LayerPixel weighted(const LayerPixel &s, float fs, const LayerPixel &d, float fd) {
            return sum(scaled(s, fs), scaled(d, fd));
        }

        LayerPixel plus(const LayerPixel &s, const LayerPixel &d) {
            return LayerPixel{
                std::min(1.0f, s.r + d.r), std::min(1.0f, s.g + d.g), std::min(1.0f, s.b + d.b),
                std::min(1.0f, s.a + d.a)
            };
        }

        Rgb unpremultiplied(const LayerPixel &p) {
            if (p.a <= 0.0f) return Rgb{};

            return Rgb{p.r / p.a, p.g / p.a, p.b / p.a};
        }

        float multiplyChannel(float cb, float cs) {
            return cb * cs;
        }

        float screenChannel(float cb, float cs) {
            return cb + cs - cb * cs;
        }

        float hardLightChannel(float cb, float cs) {
            return cs <= 0.5f ? multiplyChannel(cb, 2.0f * cs) : screenChannel(cb, 2.0f * cs - 1.0f);
        }

        float colorDodgeChannel(float cb, float cs) {
            if (cb <= 0.0f) return 0.0f;

            return cs >= 1.0f ? 1.0f : std::min(1.0f, cb / (1.0f - cs));
        }

        float colorBurnChannel(float cb, float cs) {
            if (cb >= 1.0f) return 1.0f;

            return cs <= 0.0f ? 0.0f : 1.0f - std::min(1.0f, (1.0f - cb) / cs);
        }

        float softLightChannel(float cb, float cs) {
            if (cs <= 0.5f) return cb - (1.0f - 2.0f * cs) * cb * (1.0f - cb);

            const float d = cb <= 0.25f ? ((16.0f * cb - 12.0f) * cb + 4.0f) * cb : std::sqrt(cb);

            return cb + (2.0f * cs - 1.0f) * (d - cb);
        }

        float separableChannel(CompositeMode mode, float cb, float cs) {
            switch (mode) {
                case CompositeMode::Screen: return screenChannel(cb, cs);
                case CompositeMode::Overlay: return hardLightChannel(cs, cb);
                case CompositeMode::Darken: return std::min(cb, cs);
                case CompositeMode::Lighten: return std::max(cb, cs);
                case CompositeMode::ColorDodge: return colorDodgeChannel(cb, cs);
                case CompositeMode::ColorBurn: return colorBurnChannel(cb, cs);
                case CompositeMode::HardLight: return hardLightChannel(cb, cs);
                case CompositeMode::SoftLight: return softLightChannel(cb, cs);
                case CompositeMode::Difference: return std::fabs(cb - cs);
                case CompositeMode::Exclusion: return cb + cs - 2.0f * cb * cs;
                default: return multiplyChannel(cb, cs);
            }
        }

        float luminosity(const Rgb &c) {
            return 0.3f * c.r + 0.59f * c.g + 0.11f * c.b;
        }

        float saturation(const Rgb &c) {
            return std::max({c.r, c.g, c.b}) - std::min({c.r, c.g, c.b});
        }

        Rgb clipColor(const Rgb &c) {
            const float l = luminosity(c);
            const float n = std::min({c.r, c.g, c.b});
            const float x = std::max({c.r, c.g, c.b});
            const auto clip = [&](float v) {
                if (n < 0.0f && l - n > 0.0f) v = l + (v - l) * l / (l - n);
                if (x > 1.0f && x - l > 0.0f) v = l + (v - l) * (1.0f - l) / (x - l);

                return v;
            };

            return Rgb{clip(c.r), clip(c.g), clip(c.b)};
        }

        Rgb withLuminosity(const Rgb &c, float l) {
            const float d = l - luminosity(c);

            return clipColor(Rgb{c.r + d, c.g + d, c.b + d});
        }

        Rgb withSaturation(const Rgb &c, float s) {
            float channels[3] = {c.r, c.g, c.b};
            float *order[3] = {&channels[0], &channels[1], &channels[2]};
            std::sort(std::begin(order), std::end(order), [](const float *a, const float *b) { return *a < *b; });
            float &lo = *order[0];
            float &mid = *order[1];
            float &hi = *order[2];
            if (hi > lo) {
                mid = (mid - lo) * s / (hi - lo);
                hi = s;
            } else {
                mid = 0.0f;
                hi = 0.0f;
            }
            lo = 0.0f;

            return Rgb{channels[0], channels[1], channels[2]};
        }

        Rgb nonSeparable(CompositeMode mode, const Rgb &cb, const Rgb &cs) {
            switch (mode) {
                case CompositeMode::Hue: return withLuminosity(withSaturation(cs, saturation(cb)), luminosity(cb));
                case CompositeMode::Saturation:
                    return withLuminosity(withSaturation(cb, saturation(cs)), luminosity(cb));
                case CompositeMode::Color: return withLuminosity(cs, luminosity(cb));
                default: return withLuminosity(cb, luminosity(cs));
            }
        }

        bool isNonSeparable(CompositeMode mode) {
            return mode >= CompositeMode::Hue;
        }

        Rgb blended(CompositeMode mode, const Rgb &cb, const Rgb &cs) {
            if (isNonSeparable(mode)) return nonSeparable(mode, cb, cs);

            return Rgb{
                separableChannel(mode, cb.r, cs.r), separableChannel(mode, cb.g, cs.g),
                separableChannel(mode, cb.b, cs.b)
            };
        }

        LayerPixel blend(const LayerPixel &s, const LayerPixel &d, CompositeMode mode) {
            const Rgb mixed = blended(mode, unpremultiplied(d), unpremultiplied(s));
            const float both = s.a * d.a;
            const LayerPixel apart = weighted(s, 1.0f - d.a, d, 1.0f - s.a);

            return LayerPixel{
                apart.r + both * mixed.r, apart.g + both * mixed.g, apart.b + both * mixed.b, s.a + d.a - both
            };
        }

        LayerPixel porterDuff(const LayerPixel &s, const LayerPixel &d, CompositeMode mode) {
            switch (mode) {
                case CompositeMode::Clear: return LayerPixel{};
                case CompositeMode::Src: return s;
                case CompositeMode::Dest: return d;
                case CompositeMode::DestOver: return weighted(s, 1.0f - d.a, d, 1.0f);
                case CompositeMode::SrcIn: return scaled(s, d.a);
                case CompositeMode::DestIn: return scaled(d, s.a);
                case CompositeMode::SrcOut: return scaled(s, 1.0f - d.a);
                case CompositeMode::DestOut: return scaled(d, 1.0f - s.a);
                case CompositeMode::SrcAtop: return weighted(s, d.a, d, 1.0f - s.a);
                case CompositeMode::DestAtop: return weighted(s, 1.0f - d.a, d, s.a);
                case CompositeMode::Xor: return weighted(s, 1.0f - d.a, d, 1.0f - s.a);
                case CompositeMode::Plus: return plus(s, d);
                default: return weighted(s, 1.0f, d, 1.0f - s.a);
            }
        }
    }

    LayerPixel composite(const LayerPixel &source, const LayerPixel &backdrop, CompositeMode mode) {
        if (mode >= CompositeMode::Screen) return blend(source, backdrop, mode);

        return porterDuff(source, backdrop, mode);
    }

    void compositeOnto(PaintLayer &backdrop, const PaintLayer &source, CompositeMode mode) {
        for (size_t i = 0; i < backdrop.pixels.size() && i < source.pixels.size(); ++i) {
            backdrop.pixels[i] = composite(source.pixels[i], backdrop.pixels[i], mode);
        }
    }
}
