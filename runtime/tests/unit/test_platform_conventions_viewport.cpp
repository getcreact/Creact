#include "memory_host.h"
#include "string_search.h"

#include "assets/asset_names.h"

#include "creact/creact.hpp"

#include <doctest/doctest.h>

#include <string>

namespace creact::test {
    TEST_CASE("platform conventions: JS sees the defaults in __cr_viewport.conventions") {
        MemoryAssets assets({{asset_names::kBundle, kViewportBundle}});
        RecordingRouter router;
        Host host(hostInfo(&assets, &router));
        REQUIRE(host.ok());

        const std::string viewport = viewportAfter(host, router);
        CHECK(contains(viewport, "\"colorScheme\":\"light\""));
        CHECK(contains(viewport, "\"conventions\":{\"platform\":\"unknown\""));
        CHECK(contains(viewport, "\"doubleClickMs\":500"));
        CHECK(contains(viewport, "\"caretBlinkMs\":530"));
        CHECK(contains(viewport, "\"keyRepeat\":true"));
        CHECK(contains(viewport, "\"systemColors\":{}"));
        CHECK(contains(viewport, "\"scrollProfile\":\"default\""));
        CHECK(contains(viewport, "\"pointer\":\"fine\""));
        CHECK(contains(viewport, "\"hover\":\"hover\""));
        CHECK(contains(viewport, "\"anyPointerCoarse\":false"));
        CHECK(contains(viewport, "\"contrast\":\"no-preference\""));
        CHECK(contains(viewport, "\"reducedMotion\":false"));
        CHECK(contains(viewport, "\"textScale\":1"));
        CHECK(contains(viewport, "\"accentColor\":\"#0078d4ff\""));
        CHECK(contains(viewport, "\"accentColorText\":\"#ffffffff\""));
        CHECK(contains(viewport, "\"fontSans\":\"\""));
        CHECK((contains(viewport, "\"focusRing\":\"standard\"") || contains(viewport, "\"focusRing\":\"mac\"")));

        CHECK(contains(viewport,
                       "\"deviceScale\":1,\"pointer\":\"fine\",\"hover\":\"hover\",\"anyHover\":\"hover\","
                       "\"contrast\":\"no-preference\",\"forcedColors\":false,\"reducedMotion\":false,"
                       "\"reducedTransparency\":false,\"accent\":\"#0078d4ff\",\"accentText\":\"#ffffffff\""));
        CHECK(contains(viewport, "\"anyPointer\":[\"fine\"]}"));
    }

    TEST_CASE("platform conventions: the create info conventions shape the first frame") {
        MemoryAssets assets({{asset_names::kBundle, kViewportBundle}});
        RecordingRouter router;
        Host::CreateInfo info = hostInfo(&assets, &router);
        info.conventions.platform = "android";
        info.conventions.primaryPointer = CREACT_POINTER_COARSE;
        info.conventions.primaryHover = CREACT_HOVER_NONE;
        info.conventions.scrollProfile = CREACT_SCROLL_PROFILE_ANDROID;
        info.conventions.colorScheme = CREACT_COLOR_SCHEME_DARK;
        info.conventions.reducedMotion = true;
        info.conventions.textScale = 1.3f;
        info.conventions.fontSans = "Roboto";
        info.conventions.focusRing = CREACT_FOCUS_RING_MAC;
        Host host(info);
        REQUIRE(host.ok());
        CHECK(std::string(host.lastError()).empty());

        const std::string viewport = viewportAfter(host, router);
        CHECK(contains(viewport, "\"colorScheme\":\"dark\""));
        CHECK(contains(viewport, "\"platform\":\"android\""));
        CHECK(contains(viewport, "\"pointer\":\"coarse\""));
        CHECK(contains(viewport, "\"hover\":\"none\""));
        CHECK(contains(viewport, "\"anyPointerFine\":false"));
        CHECK(contains(viewport, "\"anyPointerCoarse\":true"));
        CHECK(contains(viewport, "\"scrollProfile\":\"android\""));
        CHECK(contains(viewport, "\"reducedMotion\":true"));
        CHECK(contains(viewport, "\"textScale\":1.3"));
        CHECK(contains(viewport, "\"fontSans\":\"Roboto\""));
        CHECK(contains(viewport, "\"accentColor\":\"#4cc2ffff\""));
        CHECK(contains(viewport, "\"focusRing\":\"mac\""));
        CHECK(contains(viewport, "\"anyPointer\":[\"coarse\"]"));
        CHECK(contains(viewport, "\"reducedMotion\":true,\"reducedTransparency\""));
    }

    TEST_CASE("platform conventions: live conventions reach JS and a colour scheme change edits only the scheme") {
        MemoryAssets assets({{asset_names::kBundle, kViewportBundle}});
        RecordingRouter router;
        Host host(hostInfo(&assets, &router));
        REQUIRE(host.ok());
        viewportAfter(host, router);

        PlatformConventions c;
        c.platform = "windows";
        c.doubleClickMs = 700;
        c.contrast = CREACT_CONTRAST_MORE;
        c.forcedColors = true;
        c.accentRgba = 0x8764B8FFu;
        host.setPlatformConventions(c);

        std::string viewport = viewportAfter(host, router);
        CHECK(contains(viewport, "\"platform\":\"windows\""));
        CHECK(contains(viewport, "\"doubleClickMs\":700"));
        CHECK(contains(viewport, "\"contrast\":\"more\""));
        CHECK(contains(viewport, "\"forcedColors\":true"));
        CHECK(contains(viewport, "\"accentColor\":\"#8764b8ff\""));

        host.setColorScheme(CREACT_COLOR_SCHEME_DARK);
        viewport = viewportAfter(host, router);
        CHECK(contains(viewport, "\"colorScheme\":\"dark\""));
        CHECK(contains(viewport, "\"colorScheme\":\"dark\",\"contrast\""));
        CHECK(contains(viewport, "\"doubleClickMs\":700"));
        CHECK(contains(viewport, "\"accentColor\":\"#8764b8ff\""));

        host.setPlatformConventions({});
        viewport = viewportAfter(host, router);
        CHECK(contains(viewport, "\"colorScheme\":\"light\""));
        CHECK(contains(viewport, "\"platform\":\"unknown\""));
        CHECK(contains(viewport, "\"doubleClickMs\":500"));
    }

    TEST_CASE("platform conventions: an unchanged snapshot does not re-push the viewport") {
        MemoryAssets assets(
            {{asset_names::kBundle, "var n = 0; globalThis.__cr_invalidateViewport = function () { n++; };"
                                    "__cr_native.subscribe(function () { __cr_native.dispatch(String(n)); });"}});
        RecordingRouter router;
        Host host(hostInfo(&assets, &router));
        REQUIRE(host.ok());

        PlatformConventions c;
        c.reducedMotion = true;
        host.setPlatformConventions(c);
        host.setPlatformConventions(c);
        host.pushEvent("{}");
        settle(host);
        CHECK(router.last() == "1");
    }
}
