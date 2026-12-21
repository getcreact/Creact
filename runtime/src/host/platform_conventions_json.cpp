#include "host/platform_conventions_json.h"

#include <span>
#include <string>
#include <vector>

namespace creact {
    namespace {
        const char *keymapName(creact_keymap k) {
            return k == CREACT_KEYMAP_MAC ? "mac" : "standard";
        }

        const char *focusRingName(creact_focus_ring r) {
            return r == CREACT_FOCUS_RING_MAC ? "mac" : "standard";
        }

        const char *scrollProfileName(creact_scroll_profile p) {
            switch (p) {
                case CREACT_SCROLL_PROFILE_WINDOWS: return "windows";
                case CREACT_SCROLL_PROFILE_MACOS: return "macos";
                case CREACT_SCROLL_PROFILE_GTK: return "gtk";
                case CREACT_SCROLL_PROFILE_ANDROID: return "android";
                case CREACT_SCROLL_PROFILE_IOS: return "ios";
                default: return "default";
            }
        }

        const char *pointerName(creact_pointer_kind p) {
            if (p == CREACT_POINTER_COARSE) return "coarse";

            return p == CREACT_POINTER_NONE ? "none" : "fine";
        }

        const char *hoverName(creact_hover_kind h) {
            return h == CREACT_HOVER_NONE ? "none" : "hover";
        }

        const char *contrastName(creact_contrast c) {
            switch (c) {
                case CREACT_CONTRAST_MORE: return "more";
                case CREACT_CONTRAST_LESS: return "less";
                case CREACT_CONTRAST_CUSTOM: return "custom";
                default: return "no-preference";
            }
        }

        std::vector<std::string> anyPointerNames(uint32_t mask) {
            std::vector<std::string> names;
            if (mask & CREACT_POINTER_MASK_FINE) names.emplace_back("fine");
            if (mask & CREACT_POINTER_MASK_COARSE) names.emplace_back("coarse");

            return names;
        }

        std::string cssHex(uint32_t rgba) {
            static constexpr char kHex[] = "0123456789abcdef";
            std::string out = "#";
            for (int shift = 28; shift >= 0; shift -= 4) out += kHex[(rgba >> shift) & 0xFu];

            return out;
        }

        void addGivenColor(JsonObject &json, const char *name, uint32_t rgba) {
            if (rgba != 0) json.string(name, cssHex(rgba));
        }

        JsonObject systemColorsJson(const SystemColors &c) {
            JsonObject json;
            addGivenColor(json, "canvas", c.canvasRgba);
            addGivenColor(json, "canvasText", c.canvasTextRgba);
            addGivenColor(json, "highlight", c.highlightRgba);
            addGivenColor(json, "highlightText", c.highlightTextRgba);
            addGivenColor(json, "linkText", c.linkTextRgba);
            addGivenColor(json, "grayText", c.grayTextRgba);
            addGivenColor(json, "buttonFace", c.buttonFaceRgba);
            addGivenColor(json, "buttonText", c.buttonTextRgba);

            return json;
        }
    }

    void appendMediaFeatures(JsonObject &json, const PlatformConventions &c) {
        json.string("pointer", pointerName(c.primaryPointer));
        json.string("hover", hoverName(c.primaryHover));
        json.string("anyHover", hoverName(c.anyHover));
        json.string("contrast", contrastName(c.contrast));
        json.boolean("forcedColors", c.forcedColors);
        json.boolean("reducedMotion", c.reducedMotion);
        json.boolean("reducedTransparency", c.reducedTransparency);
        json.string("accent", cssHex(c.accentRgba));
        json.string("accentText", cssHex(c.accentTextRgba));
        json.object("conventions", platformConventionsJson(c));
        json.object("systemColors", systemColorsJson(c.systemColors));
        json.stringArray("anyPointer", anyPointerNames(c.anyPointer));
    }

    JsonObject platformConventionsJson(const PlatformConventions &c) {
        JsonObject json;
        json.string("platform", c.platform);
        json.number("wheelLinesPerNotch", c.wheelLinesPerNotch);
        json.number("wheelCharsPerNotch", c.wheelCharsPerNotch);
        json.number("wheelLinePx", c.wheelLinePx);
        json.boolean("preciseScrolling", c.preciseScrolling);
        json.integer("doubleClickMs", c.doubleClickMs);
        json.number("doubleClickDistancePx", c.doubleClickDistancePx);
        json.number("dragThresholdPx", c.dragThresholdPx);
        json.number("touchSlopPx", c.touchSlopPx);
        json.integer("longPressMs", c.longPressMs);
        json.integer("caretBlinkMs", c.caretBlinkMs);
        json.integer("caretBlinkTimeoutMs", c.caretBlinkTimeoutMs);
        json.number("caretWidthPx", c.caretWidthPx);
        json.integer("keyRepeatDelayMs", c.keyRepeatDelayMs);
        json.integer("keyRepeatIntervalMs", c.keyRepeatIntervalMs);
        json.boolean("keyRepeat", c.keyRepeat != CREACT_KEY_REPEAT_OFF);
        json.string("keymap", keymapName(c.keymap));
        json.string("scrollProfile", scrollProfileName(c.scrollProfile));
        json.string("scrollbars", c.scrollbarStyle == CREACT_SCROLLBAR_OVERLAY ? "overlay" : "classic");
        json.string("pointer", pointerName(c.primaryPointer));
        json.string("hover", hoverName(c.primaryHover));
        json.boolean("anyPointerFine", (c.anyPointer & CREACT_POINTER_MASK_FINE) != 0);
        json.boolean("anyPointerCoarse", (c.anyPointer & CREACT_POINTER_MASK_COARSE) != 0);
        json.string("anyHover", hoverName(c.anyHover));
        json.string("colorScheme", c.colorScheme == CREACT_COLOR_SCHEME_DARK ? "dark" : "light");
        json.string("contrast", contrastName(c.contrast));
        json.boolean("forcedColors", c.forcedColors);
        json.boolean("reducedMotion", c.reducedMotion);
        json.boolean("reducedTransparency", c.reducedTransparency);
        json.number("animationScale", c.animationScale);
        json.number("textScale", c.textScale);
        json.string("accentColor", cssHex(c.accentRgba));
        json.string("accentColorText", cssHex(c.accentTextRgba));
        json.string("fontSans", c.fontSans);
        json.string("fontSerif", c.fontSerif);
        json.string("fontMono", c.fontMono);
        json.string("fontEmoji", c.fontEmoji);
        json.string("locale", c.locale);
        if (c.languages.empty() && !c.locale.empty()) {
            json.stringArray("languages", std::span(&c.locale, 1));
        } else {
            json.stringArray("languages", c.languages);
        }

        json.string("timeZone", c.timeZone);
        json.string("focusRing", focusRingName(c.focusRing));

        return json;
    }
}
