#ifndef CREACT_LAYOUT_SCROLL_STATE_H
#define CREACT_LAYOUT_SCROLL_STATE_H

#include "render/style/color.h"

#include <cstddef>
#include <cstdint>
#include <memory>

namespace creact {
    struct PrimitiveNode;

    enum class OverscrollBehavior : uint8_t { Auto = 0, Contain = 1, None = 2 };

    enum class TouchAction : uint8_t {
        None = 0,
        PanX = 1u << 0,
        PanY = 1u << 1,
        PinchZoom = 1u << 2,
        DoubleTapZoom = 1u << 3,
        Manipulation = PanX | PanY | PinchZoom,
        Auto = PanX | PanY | PinchZoom | DoubleTapZoom,
    };

    constexpr TouchAction operator|(TouchAction a, TouchAction b) {
        return static_cast<TouchAction>(static_cast<uint8_t>(a) | static_cast<uint8_t>(b));
    }

    constexpr TouchAction operator&(TouchAction a, TouchAction b) {
        return static_cast<TouchAction>(static_cast<uint8_t>(a) & static_cast<uint8_t>(b));
    }

    constexpr TouchAction &operator|=(TouchAction &a, TouchAction b) {
        return a = a | b;
    }

    constexpr TouchAction &operator&=(TouchAction &a, TouchAction b) {
        return a = a & b;
    }

    constexpr bool allows(TouchAction actions, TouchAction gesture) {
        return (actions & gesture) != TouchAction::None;
    }

    enum class ScrollbarWidth : uint8_t { Auto = 0, Thin = 1, None = 2 };

    struct ScrollStyle {
        Color scrollbarThumb = kTransparent;
        Color scrollbarTrack = kTransparent;
        bool scrollbarColorSet = false;
        ScrollbarWidth scrollbarWidth = ScrollbarWidth::Auto;
        OverscrollBehavior overscrollX = OverscrollBehavior::Auto;
        OverscrollBehavior overscrollY = OverscrollBehavior::Auto;
        TouchAction touchAction = TouchAction::Auto;
        bool smooth = false;
    };

    struct ScrollAnimation {
        bool active = false;
        float from = 0.0f;
        float to = 0.0f;
        float elapsed = 0.0f;
        float duration = 0.0f;
        bool easeInOut = false;
    };

    enum class ScrollAxis : uint8_t { X, Y };

    enum class ScrollbarAxis : uint8_t { None = 0, Y = 1u << 0, X = 1u << 1 };

    constexpr ScrollbarAxis operator|(ScrollbarAxis a, ScrollbarAxis b) {
        return static_cast<ScrollbarAxis>(static_cast<uint8_t>(a) | static_cast<uint8_t>(b));
    }

    constexpr ScrollbarAxis operator&(ScrollbarAxis a, ScrollbarAxis b) {
        return static_cast<ScrollbarAxis>(static_cast<uint8_t>(a) & static_cast<uint8_t>(b));
    }

    constexpr ScrollbarAxis &operator|=(ScrollbarAxis &a, ScrollbarAxis b) {
        return a = a | b;
    }

    constexpr bool includes(ScrollbarAxis axes, ScrollbarAxis axis) {
        return (axes & axis) != ScrollbarAxis::None;
    }

    struct ScrollMotion {
        const PrimitiveNode *anchor = nullptr;
        float anchorTop = 0.0f;
        float anchorScrollY = -1.0f;
        ScrollAnimation animX;
        ScrollAnimation animY;
        float holdSeconds = 0.0f;
        float friction = 4.0f;
        float idleSeconds = 1.0e6f;
        float scrollbarAlpha = 0.0f;
        bool held = false;
        bool elasticX = false;
        bool elasticY = false;
        ScrollbarAxis scrollbarHover = ScrollbarAxis::None;
        ScrollbarAxis scrollbarDrag = ScrollbarAxis::None;
        bool overlayScrollbars = false;
        bool darkScheme = false;
    };

    inline const ScrollMotion kRestingScrollMotion{};

    struct ScrollState {
        ScrollStyle style;

        const ScrollMotion &motion() const { return motion_ ? *motion_ : kRestingScrollMotion; }

        bool hasMotion() const { return motion_ != nullptr; }

        ScrollMotion &editMotion();

        size_t sideBytes() const;

    private:
        std::unique_ptr<ScrollMotion> motion_;
    };
}

#endif
