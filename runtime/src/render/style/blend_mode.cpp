#include "render/style/blend_mode.h"

#include "core/ascii.h"
#include "render/style/css_scan.h"

#include <iterator>

namespace creact {
    namespace {
        struct BlendModeName {
            const char *name;
            BlendMode mode;
        };

        constexpr BlendModeName kBlendModeNames[] = {
            {"normal", BlendMode::Normal},         {"screen", BlendMode::Screen},
            {"multiply", BlendMode::Multiply},     {"plus-lighter", BlendMode::PlusLighter},
            {"overlay", BlendMode::Overlay},       {"darken", BlendMode::Darken},
            {"lighten", BlendMode::Lighten},       {"color-dodge", BlendMode::ColorDodge},
            {"color-burn", BlendMode::ColorBurn},  {"hard-light", BlendMode::HardLight},
            {"soft-light", BlendMode::SoftLight},  {"difference", BlendMode::Difference},
            {"exclusion", BlendMode::Exclusion},   {"hue", BlendMode::Hue},
            {"saturation", BlendMode::Saturation}, {"color", BlendMode::Color},
            {"luminosity", BlendMode::Luminosity},
        };

        static_assert(std::size(kBlendModeNames) == kAllBlendModeCount);
    }

    std::optional<BlendMode> parseBlendMode(std::string_view value) {
        const std::string_view v = trimAscii(value);
        for (const BlendModeName &entry: kBlendModeNames) {
            if (cssIEquals(v, entry.name)) return entry.mode;
        }

        return std::nullopt;
    }

    const char *blendModeName(BlendMode mode) {
        for (const BlendModeName &entry: kBlendModeNames) {
            if (entry.mode == mode) return entry.name;
        }

        return "normal";
    }

    BlendEquation blendEquation(BlendMode mode) {
        switch (mode) {
            case BlendMode::Screen:
                return BlendEquation{
                    BlendFactor::One, BlendFactor::OneMinusSrcColor, BlendFactor::One, BlendFactor::OneMinusSrcAlpha
                };
            case BlendMode::Multiply:
                return BlendEquation{
                    BlendFactor::DstColor, BlendFactor::OneMinusSrcAlpha, BlendFactor::One,
                    BlendFactor::OneMinusSrcAlpha
                };
            case BlendMode::PlusLighter:
                return BlendEquation{BlendFactor::One, BlendFactor::One, BlendFactor::One, BlendFactor::One};
            default: break;
        }

        return BlendEquation{};
    }
}
