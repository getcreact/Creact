#include "host/platform_conventions.h"

#include "host/platform_locale.h"
#include "render/caret/caret_blink.h"
#include "render/style/color.h"
#include "render/style/paint_effects.h"

#include <cmath>
#include <cstdint>
#include <string>

namespace creact {
    namespace {
        constexpr float kWheelLinesPerNotch = 3.0f;
        constexpr float kWheelCharsPerNotch = 3.0f;
        constexpr float kWheelLinePx = 100.0f / 3.0f;
        constexpr int kDoubleClickMs = 500;
        constexpr float kDoubleClickDistancePx = 4.0f;
        constexpr float kDragThresholdPx = 4.0f;
        constexpr float kTouchSlopPx = 8.0f;
        constexpr int kLongPressMs = 500;
        constexpr float kCaretWidthPx = 1.0f;
        constexpr int kKeyRepeatDelayMs = 500;
        constexpr int kKeyRepeatIntervalMs = 33;

        float length(float v, float def, const char *field, ConventionProblems &problems) {
            if (!std::isfinite(v) || v < 0.0f) {
                problems.add(field, std::to_string(v));

                return def;
            }

            return v == 0.0f ? def : v;
        }

        int duration(int v, int def, const char *field, ConventionProblems &problems) {
            if (v < 0) {
                problems.add(field, std::to_string(v));

                return def;
            }

            return v == 0 ? def : v;
        }

        float wheelLines(float v, float def, const char *field, ConventionProblems &problems) {
            if (!std::isfinite(v)) {
                problems.add(field, std::to_string(v));

                return def;
            }

            if (v < 0.0f) return -1.0f;

            return v == 0.0f ? def : v;
        }

        float animationScale(float v, ConventionProblems &problems) {
            if (!std::isfinite(v)) {
                problems.add("animation_scale", std::to_string(v));

                return 1.0f;
            }

            if (v < 0.0f) return 0.0f;

            return v == 0.0f ? 1.0f : v;
        }

        template<typename E>
        E enumIn(E v, E first, E last, E fallback, const char *field, ConventionProblems &problems) {
            if (static_cast<int>(v) < static_cast<int>(first) || static_cast<int>(v) > static_cast<int>(last)) {
                problems.add(field, std::to_string(static_cast<int>(v)));

                return fallback;
            }

            return v;
        }

        creact_keymap buildKeymap() {
#if defined(__APPLE__)
            return CREACT_KEYMAP_MAC;
#else
            return CREACT_KEYMAP_STANDARD;
#endif
        }

        creact_focus_ring buildFocusRing() {
#if defined(__APPLE__)
            return CREACT_FOCUS_RING_MAC;
#else
            return CREACT_FOCUS_RING_STANDARD;
#endif
        }

        uint32_t pointerBit(creact_pointer_kind kind) {
            if (kind == CREACT_POINTER_FINE) return CREACT_POINTER_MASK_FINE;

            if (kind == CREACT_POINTER_COARSE) return CREACT_POINTER_MASK_COARSE;

            return 0;
        }

        uint32_t textOn(uint32_t accent) {
            return prefersDarkText(Color::fromHex(accent)) ? 0x000000FFu : 0xFFFFFFFFu;
        }

        void resolveInput(const PlatformConventions &in, PlatformConventions &out, ConventionProblems &problems) {
            out.wheelLinesPerNotch = wheelLines(in.wheelLinesPerNotch, kWheelLinesPerNotch, "wheel_lines_per_notch",
                                                problems);
            out.wheelCharsPerNotch = wheelLines(in.wheelCharsPerNotch, kWheelCharsPerNotch, "wheel_chars_per_notch",
                                                problems);
            out.wheelLinePx = length(in.wheelLinePx, kWheelLinePx, "wheel_line_px", problems);
            out.doubleClickMs = duration(in.doubleClickMs, kDoubleClickMs, "double_click_ms", problems);
            out.doubleClickDistancePx = length(in.doubleClickDistancePx, kDoubleClickDistancePx,
                                               "double_click_distance_px", problems);
            out.dragThresholdPx = length(in.dragThresholdPx, kDragThresholdPx, "drag_threshold_px", problems);
            out.touchSlopPx = length(in.touchSlopPx, kTouchSlopPx, "touch_slop_px", problems);
            out.longPressMs = duration(in.longPressMs, kLongPressMs, "long_press_ms", problems);

            if (in.caretBlinkMs < 0) out.caretBlinkMs = -1;
            else if (in.caretBlinkMs > 0) out.caretBlinkMs = in.caretBlinkMs;
            else out.caretBlinkMs = kDefaultCaretBlinkMs;

            out.caretBlinkTimeoutMs = in.caretBlinkTimeoutMs > 0 ? in.caretBlinkTimeoutMs : 0;
            out.caretWidthPx = length(in.caretWidthPx, kCaretWidthPx, "caret_width_px", problems);
            out.keyRepeatDelayMs = duration(in.keyRepeatDelayMs, kKeyRepeatDelayMs, "key_repeat_delay_ms", problems);
            out.keyRepeatIntervalMs = duration(in.keyRepeatIntervalMs, kKeyRepeatIntervalMs, "key_repeat_interval_ms",
                                               problems);

            out.keyRepeat = enumIn(in.keyRepeat, CREACT_KEY_REPEAT_DEFAULT, CREACT_KEY_REPEAT_OFF,
                                   CREACT_KEY_REPEAT_DEFAULT, "key_repeat", problems);
            if (out.keyRepeat == CREACT_KEY_REPEAT_DEFAULT) out.keyRepeat = CREACT_KEY_REPEAT_ON;

            out.keymap = enumIn(in.keymap, CREACT_KEYMAP_DEFAULT, CREACT_KEYMAP_MAC, CREACT_KEYMAP_DEFAULT, "keymap",
                                problems);
            if (out.keymap == CREACT_KEYMAP_DEFAULT) out.keymap = buildKeymap();

            out.scrollProfile = enumIn(in.scrollProfile, CREACT_SCROLL_PROFILE_DEFAULT, CREACT_SCROLL_PROFILE_IOS,
                                       CREACT_SCROLL_PROFILE_DEFAULT, "scroll_profile", problems);
            out.scrollbarStyle = enumIn(in.scrollbarStyle, CREACT_SCROLLBAR_DEFAULT, CREACT_SCROLLBAR_OVERLAY,
                                        CREACT_SCROLLBAR_DEFAULT, "scrollbar_style", problems);
            if (out.scrollbarStyle == CREACT_SCROLLBAR_DEFAULT) out.scrollbarStyle = CREACT_SCROLLBAR_CLASSIC;
        }

        void resolvePointer(const PlatformConventions &in, PlatformConventions &out, ConventionProblems &problems) {
            out.primaryPointer = enumIn(in.primaryPointer, CREACT_POINTER_DEFAULT, CREACT_POINTER_NONE,
                                        CREACT_POINTER_DEFAULT, "primary_pointer", problems);
            if (out.primaryPointer == CREACT_POINTER_DEFAULT) out.primaryPointer = CREACT_POINTER_FINE;

            out.primaryHover = enumIn(in.primaryHover, CREACT_HOVER_DEFAULT, CREACT_HOVER_NONE, CREACT_HOVER_DEFAULT,
                                      "primary_hover", problems);
            if (out.primaryHover == CREACT_HOVER_DEFAULT) {
                out.primaryHover = out.primaryPointer == CREACT_POINTER_FINE ? CREACT_HOVER_HOVER : CREACT_HOVER_NONE;
            }

            constexpr uint32_t kKnownBits = CREACT_POINTER_MASK_FINE | CREACT_POINTER_MASK_COARSE;
            if (in.anyPointer & ~kKnownBits) {
                problems.add("any_pointer", std::to_string(static_cast<int>(in.anyPointer)));
            }

            out.anyPointer = in.anyPointer & kKnownBits;
            if (out.anyPointer == 0) out.anyPointer = pointerBit(out.primaryPointer);

            out.anyHover = enumIn(in.anyHover, CREACT_HOVER_DEFAULT, CREACT_HOVER_NONE, CREACT_HOVER_DEFAULT,
                                  "any_hover", problems);
            if (out.anyHover == CREACT_HOVER_DEFAULT) {
                out.anyHover = (out.anyPointer & CREACT_POINTER_MASK_FINE) ? CREACT_HOVER_HOVER : out.primaryHover;
            }
        }

        void resolveAppearance(const PlatformConventions &in, PlatformConventions &out, ConventionProblems &problems) {
            out.colorScheme = enumIn(in.colorScheme, CREACT_COLOR_SCHEME_LIGHT, CREACT_COLOR_SCHEME_DARK,
                                     CREACT_COLOR_SCHEME_LIGHT, "color_scheme", problems);
            out.contrast = enumIn(in.contrast, CREACT_CONTRAST_DEFAULT, CREACT_CONTRAST_CUSTOM, CREACT_CONTRAST_DEFAULT,
                                  "contrast", problems);
            if (out.contrast == CREACT_CONTRAST_DEFAULT) out.contrast = CREACT_CONTRAST_NO_PREFERENCE;

            out.animationScale = animationScale(in.animationScale, problems);
            out.textScale = length(in.textScale, 1.0f, "text_scale", problems);

            out.accentRgba = in.accentRgba != 0 ? in.accentRgba
                                                : (out.colorScheme == CREACT_COLOR_SCHEME_DARK ? kDefaultDarkAccentRgba
                                                                                               : kDefaultAccentRgba);
            out.accentTextRgba = in.accentTextRgba != 0 ? in.accentTextRgba : textOn(out.accentRgba);

            out.focusRing = enumIn(in.focusRing, CREACT_FOCUS_RING_DEFAULT, CREACT_FOCUS_RING_MAC,
                                   CREACT_FOCUS_RING_DEFAULT, "focus_ring", problems);
            if (out.focusRing == CREACT_FOCUS_RING_DEFAULT) out.focusRing = buildFocusRing();

            if (out.platform.empty()) out.platform = "unknown";
        }
    }

    void ConventionProblems::add(const char *field, const std::string &value) {
        if (!out_) return;

        if (!out_->empty()) *out_ += "; ";

        *out_ += std::string("invalid ") + field + " " + value + ", using the default";
    }

    PlatformConventions resolvePlatformConventions(const PlatformConventions &in, std::string *problems) {
        ConventionProblems notes(problems);
        PlatformConventions out = in;
        resolveInput(in, out, notes);
        resolvePointer(in, out, notes);
        resolveAppearance(in, out, notes);
        resolveLocale(in, out, notes);

        return out;
    }

    SystemFontFamilies systemFontFamiliesOf(const PlatformConventions &c) {
        return SystemFontFamilies{c.fontSans,     c.fontSerif,     c.fontMono,     c.fontEmoji,
                                  c.fontSansFile, c.fontSerifFile, c.fontMonoFile, c.fontEmojiFile};
    }
}
