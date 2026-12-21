#include "c_host_fixture.h"
#include "creact/creact.h"
#include "creact/modules/browser_layout.h"
#include "module_host_fixture.h"
#include "string_search.h"

#include <doctest/doctest.h>

#include <string>

namespace creact::test {
    namespace {
        void offerBrowserLayoutOnly(CBundleHostInfo &setup) {
            static const creact_module *const offered[] = {creact_module_browser_layout()};
            setup.info.modules = nullptr;
            setup.info.module_count = 0;
            setup.info.available_modules = offered;
            setup.info.available_module_count = 1;
        }

        void installNothing(CBundleHostInfo &setup) {
            setup.info.modules = nullptr;
            setup.info.module_count = 0;
        }

        std::string dispatchedOrigin(CBundleHostInfo &setup) {
            const HostGuard guard(setup.info);
            REQUIRE(creact_host_ok(guard.host));

            settle(guard.host);
            creact_host_push_event(guard.host, "{}", 2);
            settle(guard.host);

            return setup.bundle.dispatched;
        }
    }

    TEST_CASE("module C API: a host without modules uses native layout, browser-layout makes it a browser") {
        CBundleHostInfo bare(kRowBundle);
        installNothing(bare);
        CHECK(dispatchedOrigin(bare) == kNativeOrigin);

        CBundleHostInfo browser(kRowBundle);
        CHECK(dispatchedOrigin(browser) == kBrowserOrigin);
    }

    TEST_CASE("module C API: the manifest picks from the available modules") {
        CBundleHostInfo setup(kRowBundle);
        setup.bundle.modulesManifest = kAsksForBrowserLayout;
        offerBrowserLayoutOnly(setup);

        CHECK(dispatchedOrigin(setup) == kBrowserOrigin);
    }

    TEST_CASE("module C API: an unknown manifest module fails the create and names the C function") {
        CBundleHostInfo setup(kRowBundle);
        setup.bundle.modulesManifest = R"({"version":1,"modules":["gif-decode"]})";
        offerBrowserLayoutOnly(setup);
        const HostGuard guard(setup.info);

        CHECK_FALSE(creact_host_ok(guard.host));
        CHECK(contains(creact_host_last_error(guard.host),
                       "add creact_module_gif_decode() from creact/modules/gif_decode.h"));
        CHECK_FALSE(contains(creact_host_last_error(guard.host), "creact::gifDecode"));
    }

    TEST_CASE("module C API: a manifest that asks for modules fails the create when none are offered") {
        CBundleHostInfo setup(kRowBundle);
        setup.bundle.modulesManifest = kAsksForBrowserLayout;
        installNothing(setup);
        const HostGuard guard(setup.info);

        CHECK_FALSE(creact_host_ok(guard.host));
        CHECK(contains(creact_host_last_error(guard.host),
                       "add creact_module_browser_layout() from creact/modules/browser_layout.h to "
                       "creact_host_create_info.available_modules"));
    }
}
