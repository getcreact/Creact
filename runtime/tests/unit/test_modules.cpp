#include "creact/creact.hpp"
#include "creact/modules/browser_layout.hpp"
#include "creact/modules/svg_raster.hpp"
#include "memory_host.h"
#include "module_host_fixture.h"
#include "string_search.h"

#include <doctest/doctest.h>

#include <ostream>
#include <string>
#include <utility>

namespace creact::test {
    TEST_CASE("modules: a host without modules uses native layout, browser-layout makes it a browser") {
        MemoryAssets assets = rowAssets();
        RecordingRouter nativeRouter;
        creact::Host native(bareInfo(&assets, &nativeRouter));
        REQUIRE(native.ok());
        CHECK(secondChildOrigin(native, nativeRouter) == kNativeOrigin);

        RecordingRouter browserRouter;
        creact::Host::CreateInfo info = bareInfo(&assets, &browserRouter);
        info.modules = {creact::browserLayout()};
        creact::Host browser(std::move(info));
        REQUIRE(browser.ok());
        CHECK(secondChildOrigin(browser, browserRouter) == kBrowserOrigin);
    }

    TEST_CASE("modules: naming a module twice, in both lists, or twice in the manifest is fine") {
        MemoryAssets assets = rowAssets(R"({"version":1,"modules":["browser-layout","browser-layout"]})");
        RecordingRouter router;
        creact::Host::CreateInfo info = bareInfo(&assets, &router);
        info.modules = {creact::browserLayout(), creact::browserLayout()};
        info.availableModules = {creact::browserLayout()};
        creact::Host host(std::move(info));
        REQUIRE(host.ok());
        CHECK(std::string(host.lastError()).empty());
        CHECK(secondChildOrigin(host, router) == kBrowserOrigin);
    }

    TEST_CASE("modules: the bundle's manifest picks from the available modules") {
        MemoryAssets asking = rowAssets(kAsksForBrowserLayout);
        RecordingRouter askingRouter;
        creact::Host::CreateInfo askingInfo = bareInfo(&asking, &askingRouter);
        askingInfo.availableModules = {creact::browserLayout()};
        creact::Host browser(std::move(askingInfo));
        REQUIRE(browser.ok());
        CHECK(secondChildOrigin(browser, askingRouter) == kBrowserOrigin);

        MemoryAssets lean = rowAssets(kAsksForNothing);
        RecordingRouter leanRouter;
        creact::Host::CreateInfo leanInfo = bareInfo(&lean, &leanRouter);
        leanInfo.availableModules = {creact::browserLayout()};
        creact::Host native(std::move(leanInfo));
        REQUIRE(native.ok());
        CHECK(secondChildOrigin(native, leanRouter) == kNativeOrigin);
    }

    TEST_CASE("modules: hosts in one process keep their own modules") {
        MemoryAssets assets = rowAssets();
        RecordingRouter browserRouter;
        RecordingRouter nativeRouter;
        creact::Host::CreateInfo browserInfo = bareInfo(&assets, &browserRouter);
        browserInfo.modules = {creact::browserLayout()};
        creact::Host browser(std::move(browserInfo));
        creact::Host native(bareInfo(&assets, &nativeRouter));
        REQUIRE(browser.ok());
        REQUIRE(native.ok());

        CHECK(secondChildOrigin(native, nativeRouter) == kNativeOrigin);
        CHECK(secondChildOrigin(browser, browserRouter) == kBrowserOrigin);
    }

    TEST_CASE("modules: svg-raster is offered and installed like any other module") {
        CHECK(creact::svgRaster().name() == "svg-raster");

        MemoryAssets assets = rowAssets(R"({"version":1,"modules":["browser-layout","svg-raster"]})");
        RecordingRouter router;
        creact::Host::CreateInfo info = bareInfo(&assets, &router);
        info.availableModules = {creact::browserLayout(), creact::svgRaster()};
        creact::Host host(std::move(info));
        REQUIRE(host.ok());
        CHECK(std::string(host.lastError()).empty());
        CHECK(secondChildOrigin(host, router) == kBrowserOrigin);
    }

    TEST_CASE("modules: a manifest module the host does not offer fails the create") {
        MemoryAssets assets = rowAssets(R"({"version":1,"modules":["browser-layout","svg-raster"]})");
        RecordingRouter router;
        creact::Host::CreateInfo info = bareInfo(&assets, &router);
        info.availableModules = {creact::browserLayout()};
        creact::Host host(std::move(info));

        CHECK_FALSE(host.ok());
        CHECK(contains(host.lastError(), R"(asks for "svg-raster")"));
        CHECK(contains(host.lastError(), "creact::svgRaster()"));
    }

    TEST_CASE("modules: a malformed manifest fails the create") {
        MemoryAssets assets = rowAssets(R"({"version":7,"modules":[]})");
        RecordingRouter router;
        creact::Host::CreateInfo info = bareInfo(&assets, &router);
        info.availableModules = {creact::browserLayout()};
        creact::Host host(std::move(info));

        CHECK_FALSE(host.ok());
        CHECK(contains(host.lastError(), "creact-modules.json has a \"version\" this runtime does not read"));
    }

    TEST_CASE("modules: a null module fails the create") {
        MemoryAssets assets = rowAssets();
        RecordingRouter router;
        creact::Host::CreateInfo info = bareInfo(&assets, &router);
        info.availableModules = {creact::browserLayout(), creact::Module(nullptr)};
        creact::Host host(std::move(info));

        CHECK_FALSE(host.ok());
        CHECK(contains(host.lastError(), "availableModules[1] is null"));
    }

    TEST_CASE("modules: available modules without a manifest install nothing and say so") {
        MemoryAssets assets = rowAssets();
        RecordingRouter router;
        creact::Host::CreateInfo info = bareInfo(&assets, &router);
        info.availableModules = {creact::browserLayout()};
        creact::Host host(std::move(info));

        REQUIRE(host.ok());
        CHECK(contains(host.lastError(), "no creact-modules.json beside the bundle"));
        CHECK(secondChildOrigin(host, router) == kNativeOrigin);
    }

    TEST_CASE("modules: a manifest that asks for modules fails the create of a host that offers none") {
        MemoryAssets assets = rowAssets(kAsksForBrowserLayout);
        RecordingRouter router;
        creact::Host host(bareInfo(&assets, &router));

        CHECK_FALSE(host.ok());
        CHECK(contains(host.lastError(), R"(asks for "browser-layout", which this host does not offer)"));
        CHECK(contains(host.lastError(), "creact::browserLayout()"));
    }

    TEST_CASE("modules: a host that offers none runs a bundle that asks for none quietly") {
        MemoryAssets withoutManifest = rowAssets();
        RecordingRouter withoutRouter;
        creact::Host withoutHost(bareInfo(&withoutManifest, &withoutRouter));
        REQUIRE(withoutHost.ok());
        CHECK(std::string(withoutHost.lastError()).empty());
        CHECK(secondChildOrigin(withoutHost, withoutRouter) == kNativeOrigin);

        MemoryAssets emptyManifest = rowAssets(kAsksForNothing);
        RecordingRouter emptyRouter;
        creact::Host emptyHost(bareInfo(&emptyManifest, &emptyRouter));
        REQUIRE(emptyHost.ok());
        CHECK(std::string(emptyHost.lastError()).empty());
        CHECK(secondChildOrigin(emptyHost, emptyRouter) == kNativeOrigin);
    }

    TEST_CASE("modules: a manifest module the host always installs needs no available modules") {
        MemoryAssets assets = rowAssets(kAsksForBrowserLayout);
        RecordingRouter router;
        creact::Host::CreateInfo info = bareInfo(&assets, &router);
        info.modules = {creact::browserLayout()};
        creact::Host host(std::move(info));

        REQUIRE(host.ok());
        CHECK(std::string(host.lastError()).empty());
        CHECK(secondChildOrigin(host, router) == kBrowserOrigin);
    }

    TEST_CASE("modules: a malformed manifest fails the create of a host that offers none") {
        MemoryAssets assets = rowAssets(R"({"version":1})");
        RecordingRouter router;
        creact::Host host(bareInfo(&assets, &router));

        CHECK_FALSE(host.ok());
        CHECK(contains(host.lastError(), "creact-modules.json has no \"modules\" array"));
    }
}
