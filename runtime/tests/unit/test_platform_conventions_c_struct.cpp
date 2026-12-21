#include "string_search.h"

#include "core/json_write.h"
#include "host/c_conventions.h"
#include "host/platform_conventions.h"
#include "host/platform_conventions_json.h"

#include "creact/creact.h"
#include "creact/creact.hpp"

#include <doctest/doctest.h>

#include <optional>
#include <string>

namespace creact::test {
    namespace {
        creact_platform_conventions cConventions() {
            creact_platform_conventions c{};
            c.struct_size = sizeof(c);

            return c;
        }
    }

    TEST_CASE("platform conventions: out-of-range C enum values fall back to their defaults and are reported") {
        creact_platform_conventions c = cConventions();
        c.keymap = 9;
        c.scroll_profile = 42;
        c.scrollbar_style = -1;
        c.primary_pointer = 4;
        c.primary_hover = 3;
        c.any_hover = 7;
        c.color_scheme = 2;
        c.contrast = 99;
        c.focus_ring = 3;
        c.key_repeat = 3;

        std::string error;
        std::string problems;
        const std::optional<PlatformConventions> converted = convertPlatformConventions(&c, &problems, &error);
        REQUIRE(converted);
        const PlatformConventions &out = *converted;
        CHECK(error.empty());
        CHECK(out.keymap == CREACT_KEYMAP_DEFAULT);
        CHECK(out.scrollProfile == CREACT_SCROLL_PROFILE_DEFAULT);
        CHECK(out.scrollbarStyle == CREACT_SCROLLBAR_DEFAULT);
        CHECK(out.primaryPointer == CREACT_POINTER_DEFAULT);
        CHECK(out.primaryHover == CREACT_HOVER_DEFAULT);
        CHECK(out.anyHover == CREACT_HOVER_DEFAULT);
        CHECK(out.colorScheme == CREACT_COLOR_SCHEME_LIGHT);
        CHECK(out.contrast == CREACT_CONTRAST_DEFAULT);
        CHECK(out.focusRing == CREACT_FOCUS_RING_DEFAULT);
        CHECK(out.keyRepeat == CREACT_KEY_REPEAT_DEFAULT);
        for (const char *report:
             {"invalid keymap 9", "invalid scroll_profile 42", "invalid scrollbar_style -1",
              "invalid primary_pointer 4", "invalid primary_hover 3", "invalid any_hover 7", "invalid color_scheme 2",
              "invalid contrast 99", "invalid focus_ring 3", "invalid key_repeat 3"}) {
            CHECK_MESSAGE(contains(problems, report), report);
        }
    }

    TEST_CASE("platform conventions: the last enum value of each C field is accepted without a report") {
        creact_platform_conventions c = cConventions();
        c.keymap = CREACT_KEYMAP_MAC;
        c.scroll_profile = CREACT_SCROLL_PROFILE_IOS;
        c.scrollbar_style = CREACT_SCROLLBAR_OVERLAY;
        c.primary_pointer = CREACT_POINTER_NONE;
        c.primary_hover = CREACT_HOVER_NONE;
        c.any_hover = CREACT_HOVER_NONE;
        c.color_scheme = CREACT_COLOR_SCHEME_DARK;
        c.contrast = CREACT_CONTRAST_CUSTOM;
        c.focus_ring = CREACT_FOCUS_RING_MAC;
        c.key_repeat = CREACT_KEY_REPEAT_OFF;

        std::string error;
        std::string problems;
        const std::optional<PlatformConventions> converted = convertPlatformConventions(&c, &problems, &error);
        REQUIRE(converted);
        const PlatformConventions &out = *converted;
        CHECK(problems.empty());
        CHECK(out.keymap == CREACT_KEYMAP_MAC);
        CHECK(out.scrollProfile == CREACT_SCROLL_PROFILE_IOS);
        CHECK(out.scrollbarStyle == CREACT_SCROLLBAR_OVERLAY);
        CHECK(out.primaryPointer == CREACT_POINTER_NONE);
        CHECK(out.primaryHover == CREACT_HOVER_NONE);
        CHECK(out.anyHover == CREACT_HOVER_NONE);
        CHECK(out.colorScheme == CREACT_COLOR_SCHEME_DARK);
        CHECK(out.contrast == CREACT_CONTRAST_CUSTOM);
        CHECK(out.focusRing == CREACT_FOCUS_RING_MAC);
        CHECK(out.keyRepeat == CREACT_KEY_REPEAT_OFF);
        CHECK(resolvePlatformConventions(out, nullptr).keyRepeat == CREACT_KEY_REPEAT_OFF);
    }

    TEST_CASE("platform conventions: system colors cross the C struct and reach JS, unset ones stay out") {
        creact_platform_conventions c = cConventions();
        c.system_colors.canvas_rgba = 0x101010FFu;
        c.system_colors.canvas_text_rgba = 0xEEEEEEFFu;
        c.system_colors.highlight_rgba = 0xFF8800FFu;
        c.system_colors.highlight_text_rgba = 0x000000FFu;
        c.system_colors.link_text_rgba = 0x00FFFFFFu;
        c.system_colors.gray_text_rgba = 0x777777FFu;
        c.system_colors.button_face_rgba = 0x202020FFu;
        c.system_colors.button_text_rgba = 0xFAFAFAFFu;

        std::string error;
        std::string problems;
        const std::optional<PlatformConventions> converted = convertPlatformConventions(&c, &problems, &error);
        REQUIRE(converted);
        const PlatformConventions &out = *converted;
        const SystemColors expected{0x101010FFu, 0xEEEEEEFFu, 0xFF8800FFu, 0x000000FFu,
                                    0x00FFFFFFu, 0x777777FFu, 0x202020FFu, 0xFAFAFAFFu};
        CHECK(out.systemColors == expected);

        JsonObject json;
        appendMediaFeatures(json, resolvePlatformConventions(out, nullptr));
        CHECK(contains(json.str(), "\"systemColors\":{\"canvas\":\"#101010ff\",\"canvasText\":\"#eeeeeeff\","
                                   "\"highlight\":\"#ff8800ff\",\"highlightText\":\"#000000ff\","
                                   "\"linkText\":\"#00ffffff\",\"grayText\":\"#777777ff\","
                                   "\"buttonFace\":\"#202020ff\",\"buttonText\":\"#fafafaff\"}"));

        PlatformConventions partial;
        partial.systemColors.highlightRgba = 0x336699FFu;
        JsonObject partialJson;
        appendMediaFeatures(partialJson, resolvePlatformConventions(partial, nullptr));
        CHECK(contains(partialJson.str(), "\"systemColors\":{\"highlight\":\"#336699ff\"}"));
    }
}
