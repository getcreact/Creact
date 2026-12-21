#include "c_host_fixture.h"
#include "memory_host.h"
#include "string_search.h"

#include "creact/creact.h"

#include <doctest/doctest.h>

#include <string>

namespace creact::test {
    namespace {
        creact_platform_conventions cConventions() {
            creact_platform_conventions c{};
            c.struct_size = sizeof(c);

            return c;
        }

        std::string viewportOf(const HostGuard &guard, const CBundleHostInfo &setup) {
            creact_host_push_event(guard.host, "{}", 2);
            settle(guard.host);

            return setup.bundle.dispatched;
        }
    }

    TEST_CASE("platform conventions: an out-of-range enum at create time is reported on the host") {
        creact_platform_conventions conventions = cConventions();
        conventions.keymap = 9;
        CBundleHostInfo setup(kViewportBundle);
        setup.info.conventions = &conventions;
        HostGuard guard(setup.info);

        REQUIRE(creact_host_ok(guard.host));
        CHECK(contains(creact_host_last_error(guard.host), "creact_host_create_info.conventions: invalid keymap 9"));
    }

    TEST_CASE("platform conventions: create rejects an unreadable conventions struct") {
        creact_platform_conventions conventions{};
        conventions.struct_size = 8;
        creact_host_create_info ci = brokenCHostInfo();
        ci.conventions = &conventions;

        CHECK(creact_host_create(&ci) == nullptr);
        CHECK(contains(creact_host_last_error(nullptr), "creact_platform_conventions"));
    }

    TEST_CASE("platform conventions: the C struct applies at create time and live") {
        CBundleHostInfo setup(kViewportBundle);
        creact_platform_conventions conventions = cConventions();
        conventions.platform = "linux";
        conventions.scroll_profile = CREACT_SCROLL_PROFILE_GTK;
        conventions.color_scheme = CREACT_COLOR_SCHEME_DARK;
        setup.info.conventions = &conventions;
        HostGuard guard(setup.info);
        REQUIRE(creact_host_ok(guard.host));

        const std::string created = viewportOf(guard, setup);
        CHECK(contains(created, "\"platform\":\"linux\""));
        CHECK(contains(created, "\"scrollProfile\":\"gtk\""));
        CHECK(contains(created, "\"colorScheme\":\"dark\""));

        creact_platform_conventions live = cConventions();
        live.platform = "macos";
        live.keymap = CREACT_KEYMAP_MAC;
        live.precise_scrolling = true;
        live.scrollbar_style = CREACT_SCROLLBAR_OVERLAY;
        creact_host_set_platform_conventions(guard.host, &live);
        const std::string updated = viewportOf(guard, setup);
        CHECK(contains(updated, "\"platform\":\"macos\""));
        CHECK(contains(updated, "\"keymap\":\"mac\""));
        CHECK(contains(updated, "\"preciseScrolling\":true"));
        CHECK(contains(updated, "\"scrollbars\":\"overlay\""));
        CHECK(contains(updated, "\"colorScheme\":\"light\""));
    }

    TEST_CASE("platform conventions: a short or invalid C struct is refused and null resets to the defaults") {
        CBundleHostInfo setup(kViewportBundle);
        HostGuard guard(setup.info);
        REQUIRE(creact_host_ok(guard.host));
        creact_platform_conventions live = cConventions();
        live.platform = "macos";
        creact_host_set_platform_conventions(guard.host, &live);
        REQUIRE(contains(viewportOf(guard, setup), "\"platform\":\"macos\""));

        creact_platform_conventions tooSmall{};
        tooSmall.struct_size = 4;
        creact_host_set_platform_conventions(guard.host, &tooSmall);
        CHECK(contains(viewportOf(guard, setup), "\"platform\":\"macos\""));
        CHECK(contains(creact_host_last_error(guard.host), "creact_platform_conventions.struct_size"));

        creact_platform_conventions badEnum = live;
        badEnum.contrast = 99;
        creact_host_set_platform_conventions(guard.host, &badEnum);
        CHECK(contains(creact_host_last_error(guard.host), "invalid contrast 99"));

        creact_host_set_platform_conventions(guard.host, nullptr);
        creact_host_set_platform_conventions(nullptr, &live);
        CHECK(contains(viewportOf(guard, setup), "\"platform\":\"unknown\""));
    }

    TEST_CASE("host window state: the C create info can start the window unfocused and hidden") {
        CBundleHostInfo setup("__cr_native.subscribe(function () {"
                              "  __cr_native.dispatch(JSON.stringify(__cr_native.getWindowState()));"
                              "});");
        setup.info.window_unfocused = true;
        setup.info.window_hidden = true;
        HostGuard guard(setup.info);
        REQUIRE(creact_host_ok(guard.host));
        CHECK(viewportOf(guard, setup) == R"({"focused":false,"hidden":true})");

        creact_host_create_info plain = setup.info;
        plain.window_unfocused = false;
        plain.window_hidden = false;
        setup.bundle.dispatched.clear();
        HostGuard second(plain);
        REQUIRE(creact_host_ok(second.host));
        CHECK(viewportOf(second, setup) == R"({"focused":true,"hidden":false})");
    }
}
