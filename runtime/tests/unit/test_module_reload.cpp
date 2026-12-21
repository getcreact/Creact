#include "creact/creact.hpp"
#include "creact/modules/browser_layout.hpp"
#include "memory_host.h"
#include "module_host_fixture.h"
#include "string_search.h"

#include <doctest/doctest.h>

#include <memory>
#include <string>
#include <utility>

namespace creact::test {
    namespace {
        void reloadWith(creact::Host &host, MemoryAssets assets) {
            host.adoptAssetSource(std::make_unique<MemoryAssets>(std::move(assets)));
            host.reload();
            settle(host);
        }
    }

    TEST_CASE("module reload: a reload that starts asking for modules is reported on a host that offers none") {
        MemoryAssets first = rowAssets();
        RecordingRouter router;
        creact::Host host(bareInfo(&first, &router));
        REQUIRE(host.ok());

        reloadWith(host, rowAssets(kAsksForBrowserLayout));

        CHECK(contains(host.lastError(), "hot reload: creact-modules.json now asks for [browser-layout]"));
        CHECK(secondChildOrigin(host, router) == kNativeOrigin);
    }

    TEST_CASE("module reload: a reload that asks for other modules is reported and the installed ones stay") {
        MemoryAssets first = rowAssets(kAsksForBrowserLayout);
        RecordingRouter router;
        creact::Host::CreateInfo info = bareInfo(&first, &router);
        info.availableModules = {creact::browserLayout()};
        creact::Host host(std::move(info));
        REQUIRE(host.ok());
        REQUIRE(std::string(host.lastError()).empty());

        reloadWith(host, rowAssets(kAsksForNothing));

        CHECK(host.reloadCount() == 1);
        CHECK(contains(host.lastError(), "hot reload: creact-modules.json now asks for []"));
        CHECK(contains(host.lastError(), "created with [browser-layout]"));
        CHECK(contains(host.lastError(), "recreate the host"));
        CHECK(secondChildOrigin(host, router) == kBrowserOrigin);
    }

    TEST_CASE("module reload: a reload with the same manifest stays quiet") {
        MemoryAssets first = rowAssets(kAsksForBrowserLayout);
        RecordingRouter router;
        creact::Host::CreateInfo info = bareInfo(&first, &router);
        info.availableModules = {creact::browserLayout()};
        creact::Host host(std::move(info));
        REQUIRE(host.ok());

        host.reload();
        settle(host);

        CHECK(host.reloadCount() == 1);
        CHECK(std::string(host.lastError()).empty());
    }
}
