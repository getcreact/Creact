#include "host/c_conventions.h"

#include "host/c_boundary.h"
#include "host/platform_conventions.h"

#include <cstdint>
#include <string_view>
#include <utility>
#include <vector>

namespace creact {
    namespace {
        std::vector<std::string> splitList(const char *s) {
            std::vector<std::string> out;
            std::string item;
            for (const char c: std::string_view(s ? s : "")) {
                if (c == ',') {
                    if (!item.empty()) out.push_back(std::exchange(item, {}));
                } else if (c != ' ' && c != '\t') {
                    item += c;
                }
            }

            if (!item.empty()) out.push_back(std::move(item));

            return out;
        }

        template<typename E>
        E enumOrDefault(int32_t value, E last, const char *field, ConventionProblems &problems) {
            if (value < 0 || value > static_cast<int32_t>(last)) {
                problems.add(field, std::to_string(value));

                return E{};
            }

            return static_cast<E>(value);
        }

        void copyConventionEnums(const creact_platform_conventions &c, PlatformConventions &out,
                                 ConventionProblems &problems) {
            out.keymap = enumOrDefault(c.keymap, CREACT_KEYMAP_MAC, "keymap", problems);
            out.scrollProfile = enumOrDefault(c.scroll_profile, CREACT_SCROLL_PROFILE_IOS, "scroll_profile", problems);
            out.scrollbarStyle = enumOrDefault(c.scrollbar_style, CREACT_SCROLLBAR_OVERLAY, "scrollbar_style",
                                               problems);
            out.primaryPointer = enumOrDefault(c.primary_pointer, CREACT_POINTER_NONE, "primary_pointer", problems);
            out.primaryHover = enumOrDefault(c.primary_hover, CREACT_HOVER_NONE, "primary_hover", problems);
            out.anyHover = enumOrDefault(c.any_hover, CREACT_HOVER_NONE, "any_hover", problems);
            out.colorScheme = enumOrDefault(c.color_scheme, CREACT_COLOR_SCHEME_DARK, "color_scheme", problems);
            out.contrast = enumOrDefault(c.contrast, CREACT_CONTRAST_CUSTOM, "contrast", problems);
            out.focusRing = enumOrDefault(c.focus_ring, CREACT_FOCUS_RING_MAC, "focus_ring", problems);
            out.keyRepeat = enumOrDefault(c.key_repeat, CREACT_KEY_REPEAT_OFF, "key_repeat", problems);
        }

        SystemColors systemColorsOf(const creact_system_colors &c) {
            return SystemColors{c.canvas_rgba,    c.canvas_text_rgba, c.highlight_rgba,   c.highlight_text_rgba,
                                c.link_text_rgba, c.gray_text_rgba,   c.button_face_rgba, c.button_text_rgba};
        }

        void copyConventions(const creact_platform_conventions &c, PlatformConventions &out) {
            out.wheelLinesPerNotch = c.wheel_lines_per_notch;
            out.wheelCharsPerNotch = c.wheel_chars_per_notch;
            out.wheelLinePx = c.wheel_line_px;
            out.preciseScrolling = c.precise_scrolling;
            out.doubleClickMs = c.double_click_ms;
            out.doubleClickDistancePx = c.double_click_distance_px;
            out.dragThresholdPx = c.drag_threshold_px;
            out.touchSlopPx = c.touch_slop_px;
            out.longPressMs = c.long_press_ms;
            out.caretBlinkMs = c.caret_blink_ms;
            out.caretBlinkTimeoutMs = c.caret_blink_timeout_ms;
            out.caretWidthPx = c.caret_width_px;
            out.keyRepeatDelayMs = c.key_repeat_delay_ms;
            out.keyRepeatIntervalMs = c.key_repeat_interval_ms;
            out.anyPointer = c.any_pointer;
            out.forcedColors = c.forced_colors;
            out.reducedMotion = c.reduced_motion;
            out.reducedTransparency = c.reduced_transparency;
            out.animationScale = c.animation_scale;
            out.textScale = c.text_scale;
            out.accentRgba = c.accent_rgba;
            out.accentTextRgba = c.accent_text_rgba;
            out.platform = orEmpty(c.platform);
            out.fontSans = orEmpty(c.font_sans);
            out.fontSerif = orEmpty(c.font_serif);
            out.fontMono = orEmpty(c.font_mono);
            out.fontEmoji = orEmpty(c.font_emoji);
            out.locale = orEmpty(c.locale);
            out.languages = splitList(c.languages);
            out.timeZone = orEmpty(c.time_zone);
            out.fontSansFile = orEmpty(c.font_sans_file);
            out.fontSerifFile = orEmpty(c.font_serif_file);
            out.fontMonoFile = orEmpty(c.font_mono_file);
            out.fontEmojiFile = orEmpty(c.font_emoji_file);
            out.systemColors = systemColorsOf(c.system_colors);
        }
    }

    std::optional<PlatformConventions> convertPlatformConventions(const creact_platform_conventions *in,
                                                                  std::string *problems, std::string *error) {
        const std::optional<creact_platform_conventions> c = copyVersionedStruct(in, "creact_platform_conventions",
                                                                                 error);
        if (!c) return std::nullopt;

        ConventionProblems notes(problems);
        PlatformConventions out;
        copyConventions(*c, out);
        copyConventionEnums(*c, out, notes);

        return out;
    }
}
