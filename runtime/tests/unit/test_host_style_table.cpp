#include "assets/asset_names.h"
#include "creact/creact.hpp"
#include "host/host_assets.h"
#include "memory_host.h"

#include <doctest/doctest.h>

#include <string>

namespace creact::test {
    namespace asset_names = creact::asset_names;

    namespace {
        constexpr const char *kTruncatedJson = "{\"a\": [1, 2";
    }

    TEST_CASE("host style table: a malformed style table is reported as a failed load") {
        const MemoryAssets assets({{asset_names::kStyles, kTruncatedJson}});
        creact::HostAssets hostAssets("", assets);

        std::string parseError;
        CHECK(hostAssets.loadStyleTable(&parseError) == creact::TableLoad::Malformed);
        CHECK_FALSE(parseError.empty());
    }

    TEST_CASE("host style table: a missing style table is not a failure") {
        const MemoryAssets assets({});
        creact::HostAssets hostAssets("", assets);

        std::string parseError;
        CHECK(hostAssets.loadStyleTable(&parseError) == creact::TableLoad::Missing);
        CHECK(parseError.empty());
    }

    TEST_CASE("host style table: a host with a malformed style table starts but reports it") {
        MemoryAssets assets({{asset_names::kBundle, kEchoBundle}, {asset_names::kStyles, kTruncatedJson}});
        RecordingRouter router;
        const creact::Host host(hostInfo(&assets, &router));

        CHECK(host.ok());
        CHECK(std::string(host.lastError()).find(asset_names::kStyles) != std::string::npos);
    }
}
