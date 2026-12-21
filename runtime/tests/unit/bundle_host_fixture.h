#ifndef CREACT_TESTS_UNIT_BUNDLE_HOST_FIXTURE_H
#define CREACT_TESTS_UNIT_BUNDLE_HOST_FIXTURE_H

#include "assets/asset_names.h"
#include "creact/creact.hpp"
#include "memory_host.h"

#include <doctest/doctest.h>

namespace creact::test {
    inline creact::Host::CreateInfo scaledHostInfo(creact::IAssetSource *assets, creact::IBridgeRouter *router,
                                                   float deviceScale) {
        creact::Host::CreateInfo info = hostInfo(assets, router);
        info.deviceScale = deviceScale;

        return info;
    }

    struct BundleHost {
        MemoryAssets assets;
        RecordingRouter router;
        creact::Host host;

        explicit BundleHost(const char *bundle, float deviceScale = 1.0f)
            : assets({{creact::asset_names::kBundle, bundle}}), host(scaledHostInfo(&assets, &router, deviceScale)) {
            REQUIRE(host.ok());
        }
    };
}

#endif
