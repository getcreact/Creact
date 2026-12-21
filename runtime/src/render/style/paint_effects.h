#ifndef CREACT_RENDER_STYLE_PAINT_EFFECTS_H
#define CREACT_RENDER_STYLE_PAINT_EFFECTS_H

#include "render/style/clip_path.h"
#include "render/style/color.h"
#include "render/style/filter_chain.h"
#include "render/style/focus_ring.h"
#include "render/style/length_percentage.h"
#include "render/style/object_position.h"

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace creact {
    constexpr uint32_t kDefaultAccentRgba = 0x0078D4FFu;
    constexpr uint32_t kDefaultDarkAccentRgba = 0x4CC2FFFFu;
    constexpr Color kDefaultAccent{0.0f, 120.0f / 255.0f, 212.0f / 255.0f, 1.0f};

    enum class BorderStyle : uint8_t {
        Initial = 0,
        None,
        Hidden,
        Solid,
        Dashed,
        Dotted,
        Double,
        Groove,
        Ridge,
        Inset,
        Outset,
    };

    std::optional<BorderStyle> parseBorderStyle(std::string_view value);

    void warnPaintValue(const char *key, const std::string &value);

    inline bool borderStyleHidesWidth(BorderStyle s) {
        return s == BorderStyle::None || s == BorderStyle::Hidden;
    }

    enum class Visibility : uint8_t { Inherit = 0, Visible, Hidden, Collapse };

    enum class AccentState : uint8_t { Inherit = 0, Auto, Color };

    struct FilterEffects {
        FilterSpec filter;
        float blurKey = 0.0f;
        FilterSpec backdrop;
        ClipPathSpec clipPath;

        FilterSpec effectiveFilter() const;
    };

    struct PaintEffects {
        BorderStyle borderStyle[4] = {
            BorderStyle::Initial, BorderStyle::Initial, BorderStyle::Initial, BorderStyle::Initial
        };
        BorderStyle outlineStyle = BorderStyle::None;
        Visibility visibility = Visibility::Inherit;
        ObjectFit objectFit = ObjectFit::Fill;
        bool isolate = false;
        AccentState accentState = AccentState::Inherit;
        FocusRing focusRing = FocusRing::StandardLight;
        LengthPercentage objectX{50.0f, 0.0f};
        LengthPercentage objectY{50.0f, 0.0f};
        Color accent = kDefaultAccent;
    };
}

#endif
