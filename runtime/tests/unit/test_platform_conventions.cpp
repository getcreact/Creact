#include "string_search.h"

#include "host/platform_conventions.h"
#include "render/backend/text/generic_family.h"
#include "render/backend/text/system_fonts.h"
#include "render/style/paint_effects.h"

#include "creact/creact.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace creact::test {
    TEST_CASE("platform conventions: a zeroed struct resolves to browser-like defaults") {
        std::string problems;
        const PlatformConventions c = resolvePlatformConventions({}, &problems);

        CHECK(problems.empty());
        CHECK(c.wheelLinesPerNotch == 3.0f);
        CHECK(c.wheelCharsPerNotch == 3.0f);
        CHECK(c.wheelLinePx == doctest::Approx(100.0f / 3.0f));
        CHECK_FALSE(c.preciseScrolling);
        CHECK(c.doubleClickMs == 500);
        CHECK(c.doubleClickDistancePx == 4.0f);
        CHECK(c.dragThresholdPx == 4.0f);
        CHECK(c.touchSlopPx == 8.0f);
        CHECK(c.longPressMs == 500);
        CHECK(c.caretBlinkMs == 530);
        CHECK(c.caretBlinkTimeoutMs == 0);
        CHECK(c.caretWidthPx == 1.0f);
        CHECK(c.keyRepeatDelayMs == 500);
        CHECK(c.keyRepeatIntervalMs == 33);
        CHECK(c.keyRepeat == CREACT_KEY_REPEAT_ON);
        CHECK(c.systemColors == SystemColors{});
        CHECK(c.keymap != CREACT_KEYMAP_DEFAULT);
        CHECK(c.focusRing != CREACT_FOCUS_RING_DEFAULT);
        CHECK(c.scrollProfile == CREACT_SCROLL_PROFILE_DEFAULT);
        CHECK(c.scrollbarStyle == CREACT_SCROLLBAR_CLASSIC);
        CHECK(c.primaryPointer == CREACT_POINTER_FINE);
        CHECK(c.primaryHover == CREACT_HOVER_HOVER);
        CHECK(c.anyPointer == uint32_t(CREACT_POINTER_MASK_FINE));
        CHECK(c.anyHover == CREACT_HOVER_HOVER);
        CHECK(c.colorScheme == CREACT_COLOR_SCHEME_LIGHT);
        CHECK(c.contrast == CREACT_CONTRAST_NO_PREFERENCE);
        CHECK_FALSE(c.forcedColors);
        CHECK_FALSE(c.reducedMotion);
        CHECK_FALSE(c.reducedTransparency);
        CHECK(c.animationScale == 1.0f);
        CHECK(c.textScale == 1.0f);
        CHECK(c.accentRgba == kDefaultAccentRgba);
        CHECK(c.accentTextRgba == 0xFFFFFFFFu);
        CHECK(c.platform == "unknown");
        CHECK(c.fontSans.empty());

        CHECK(resolvePlatformConventions(c, nullptr) == c);
    }

    TEST_CASE("platform conventions: negative sentinels clamp, unset fields derive from set ones, explicit values stay") {
        PlatformConventions in;
        in.wheelLinesPerNotch = -5.0f;
        in.caretBlinkMs = -3;
        in.caretBlinkTimeoutMs = -1;
        in.animationScale = -1.0f;
        in.primaryPointer = CREACT_POINTER_COARSE;
        in.primaryHover = CREACT_HOVER_NONE;
        in.colorScheme = CREACT_COLOR_SCHEME_DARK;
        in.accentTextRgba = 0x11223344u;

        const PlatformConventions c = resolvePlatformConventions(in, nullptr);
        CHECK(c.wheelLinesPerNotch == -1.0f);
        CHECK(c.caretBlinkMs == -1);
        CHECK(c.caretBlinkTimeoutMs == 0);
        CHECK(c.animationScale == 0.0f);
        CHECK(c.anyPointer == uint32_t(CREACT_POINTER_MASK_COARSE));
        CHECK(c.anyHover == CREACT_HOVER_NONE);
        CHECK(c.accentRgba == kDefaultDarkAccentRgba);
        CHECK(c.accentTextRgba == 0x11223344u);

        PlatformConventions touch;
        touch.primaryPointer = CREACT_POINTER_COARSE;
        touch.anyPointer = CREACT_POINTER_MASK_FINE | CREACT_POINTER_MASK_COARSE;
        const PlatformConventions touchResolved = resolvePlatformConventions(touch, nullptr);
        CHECK(touchResolved.primaryHover == CREACT_HOVER_NONE);
        CHECK(touchResolved.anyHover == CREACT_HOVER_HOVER);

        PlatformConventions explicitBlink;
        explicitBlink.caretBlinkMs = 400;
        CHECK(resolvePlatformConventions(explicitBlink, nullptr).caretBlinkMs == 400);

        PlatformConventions accent;
        accent.accentRgba = 0xFFD700FFu;
        CHECK(resolvePlatformConventions(accent, nullptr).accentTextRgba == 0x000000FFu);
    }

    TEST_CASE("platform conventions: invalid values fall back to their defaults and are reported") {
        PlatformConventions in;
        in.doubleClickMs = -10;
        in.dragThresholdPx = std::nanf("");
        in.textScale = -2.0f;
        in.keymap = static_cast<creact_keymap>(3);
        in.scrollProfile = static_cast<creact_scroll_profile>(6);
        in.anyPointer = 0x7;

        std::string problems;
        const PlatformConventions c = resolvePlatformConventions(in, &problems);
        CHECK(c.doubleClickMs == 500);
        CHECK(c.dragThresholdPx == 4.0f);
        CHECK(c.textScale == 1.0f);
        CHECK(c.keymap != CREACT_KEYMAP_DEFAULT);
        CHECK(c.scrollProfile == CREACT_SCROLL_PROFILE_DEFAULT);
        CHECK(c.anyPointer == uint32_t(CREACT_POINTER_MASK_FINE | CREACT_POINTER_MASK_COARSE));
        for (const char *field:
             {"double_click_ms", "drag_threshold_px", "text_scale", "keymap", "scroll_profile", "any_pointer"}) {
            CHECK_MESSAGE(contains(problems, field), field);
        }
    }

    TEST_CASE("platform conventions: locale tags use dashes, malformed tags are dropped and reported") {
        PlatformConventions in;
        in.locale = "nl_NL";
        in.languages = {"en_US", "1abc", "fr"};

        std::string problems;
        const PlatformConventions c = resolvePlatformConventions(in, &problems);
        CHECK(c.locale == "nl-NL");
        CHECK(c.languages == std::vector<std::string>{"en-US", "fr"});
        CHECK(contains(problems, "invalid languages entry 1abc"));
        CHECK_FALSE(contains(problems, "invalid locale"));

        PlatformConventions bad;
        bad.locale = "nl NL";
        std::string badProblems;
        CHECK(resolvePlatformConventions(bad, &badProblems).locale.empty());
        CHECK(contains(badProblems, "invalid locale nl NL"));
    }

    TEST_CASE("platform conventions: font files back their families, after the family name") {
        PlatformConventions conventions;
        conventions.fontSans = "Segoe UI Variable";
        conventions.fontSansFile = "C:/Windows/Fonts/SegUIVar.ttf";
        conventions.fontMonoFile = "/usr/share/fonts/mono.ttf";
        const SystemFontFamilies families = systemFontFamiliesOf(resolvePlatformConventions(conventions, nullptr));

        const std::vector<std::string> sans = genericFamilyCandidates(GenericFamily::SansSerif, families);
        REQUIRE(sans.size() >= 2);
        CHECK(sans[0] == "Segoe UI Variable");
        CHECK(sans[1] == "C:/Windows/Fonts/SegUIVar.ttf");
        const std::vector<std::string> mono = genericFamilyCandidates(GenericFamily::Monospace, families);
        REQUIRE_FALSE(mono.empty());
        CHECK(mono[0] == "/usr/share/fonts/mono.ttf");
    }
}
