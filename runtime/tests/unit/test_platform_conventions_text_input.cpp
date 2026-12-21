#include "event_builders.h"
#include "memory_host.h"

#include "assets/asset_names.h"

#include "creact/creact.hpp"

#include <doctest/doctest.h>

#include <limits>
#include <string>

namespace creact::test {
    namespace {
        constexpr float kInfinity = std::numeric_limits<float>::infinity();

        const char *const kFocusedInputBundle =
            "var h = __cr_engine.createPrimitive('textinput', "
            "'{\"width\":100,\"height\":20,\"value\":\"ab\",\"caretPos\":2,\"focused\":true}');"
            "__cr_engine.setRoot(h);";

        const char *const kFieldValueBundle =
            "var root = __cr_engine.createPrimitive('box', '{}');"
            "var field = __cr_engine.createPrimitive('textinput', '{\"width\":100,\"height\":20,\"value\":\"ab\"}');"
            "__cr_engine.appendChild(root, field);"
            "__cr_engine.setRoot(root);"
            "__cr_native.setFocus(field);"
            "__cr_native.subscribe(function () { __cr_native.dispatch('[' + __cr_native.getTextValue(field) + ']'); });";

        std::string fieldAfterCommandBackspace(Host &host, RecordingRouter &router) {
            settle(host);
            host.handleEvent(keyEvent(CREACT_EVENT_KEY_DOWN, "Backspace", CREACT_KMOD_META));
            host.handleEvent(keyEvent(CREACT_EVENT_KEY_UP, "Backspace", CREACT_KMOD_META));

            return viewportAfter(host, router);
        }

        float caretDeadline(Host &host) {
            settle(host);

            return host.nextDeadlineSeconds();
        }
    }

    TEST_CASE("platform conventions: the caret blink interval follows live updates") {
        MemoryAssets assets({{asset_names::kBundle, kFocusedInputBundle}});
        RecordingRouter router;
        Host host(hostInfo(&assets, &router));
        REQUIRE(host.ok());

        const float initial = caretDeadline(host);
        CHECK(initial > 0.0f);
        CHECK(initial <= 0.53f);

        PlatformConventions solid;
        solid.caretBlinkMs = -1;
        host.setPlatformConventions(solid);
        CHECK(caretDeadline(host) == kInfinity);

        PlatformConventions fast;
        fast.caretBlinkMs = 100;
        host.setPlatformConventions(fast);
        const float quick = caretDeadline(host);
        CHECK(quick > 0.0f);
        CHECK(quick <= 0.1f);
    }

    TEST_CASE("platform conventions: caretBlinkMs at creation sets the caret interval") {
        MemoryAssets assets({{asset_names::kBundle, kFocusedInputBundle}});
        RecordingRouter router;

        Host::CreateInfo solidInfo = hostInfo(&assets, &router);
        solidInfo.conventions.caretBlinkMs = -1;
        Host solid(solidInfo);
        REQUIRE(solid.ok());
        CHECK(caretDeadline(solid) == kInfinity);

        Host::CreateInfo fastInfo = hostInfo(&assets, &router);
        fastInfo.conventions.caretBlinkMs = 120;
        Host blinking(fastInfo);
        REQUIRE(blinking.ok());
        const float deadline = caretDeadline(blinking);
        CHECK(deadline > 0.0f);
        CHECK(deadline <= 0.12f);
    }

    TEST_CASE("platform conventions: caretBlinkTimeoutMs stops the blinking once it has passed") {
        MemoryAssets assets({{asset_names::kBundle, kFocusedInputBundle}});
        RecordingRouter router;
        Host::CreateInfo info = hostInfo(&assets, &router);
        info.conventions.caretBlinkTimeoutMs = 1;
        Host host(info);
        REQUIRE(host.ok());
        CHECK(caretDeadline(host) == kInfinity);

        host.setPlatformConventions({});
        const float deadline = caretDeadline(host);
        CHECK(deadline > 0.0f);
        CHECK(deadline <= 0.53f);
    }

    TEST_CASE("platform conventions: text editing follows the conventions keymap, not the build platform") {
        MemoryAssets assets({{asset_names::kBundle, kFieldValueBundle}});
        RecordingRouter router;

        Host::CreateInfo macInfo = hostInfo(&assets, &router);
        macInfo.conventions.keymap = CREACT_KEYMAP_MAC;
        Host mac(macInfo);
        REQUIRE(mac.ok());
        CHECK(fieldAfterCommandBackspace(mac, router) == "[]");

        Host::CreateInfo standardInfo = hostInfo(&assets, &router);
        standardInfo.conventions.keymap = CREACT_KEYMAP_STANDARD;
        Host standard(standardInfo);
        REQUIRE(standard.ok());
        CHECK(fieldAfterCommandBackspace(standard, router) == "[ab]");

        PlatformConventions live;
        live.keymap = CREACT_KEYMAP_MAC;
        standard.setPlatformConventions(live);
        CHECK(fieldAfterCommandBackspace(standard, router) == "[]");
    }
}
