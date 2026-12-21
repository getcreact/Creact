#ifndef CREACT_TESTS_UNIT_MODULE_HOST_FIXTURE_H
#define CREACT_TESTS_UNIT_MODULE_HOST_FIXTURE_H

#include "assets/asset_names.h"
#include "creact/creact.hpp"
#include "memory_host.h"

#include <map>
#include <optional>
#include <string>
#include <utility>

namespace creact::test {
    inline constexpr const char *kRowBundle =
        "var row = __cr_engine.createPrimitive('box', '{\"display\":\"flex\",\"width\":100}');"
        "var a = __cr_engine.createPrimitive('box', '{\"width\":40,\"height\":10}');"
        "var b = __cr_engine.createPrimitive('box', '{\"width\":40,\"height\":10}');"
        "__cr_engine.appendChild(row, a);"
        "__cr_engine.appendChild(row, b);"
        "__cr_engine.setRoot(row);"
        "__cr_native.subscribe(function () {"
        "  var r = __cr_native.getNodeRect(b);"
        "  __cr_native.dispatch(r.x + ',' + r.y);"
        "});";

    inline constexpr const char *kBrowserOrigin = "40,0";
    inline constexpr const char *kNativeOrigin = "0,10";
    inline constexpr const char *kAsksForBrowserLayout = R"({"version":1,"modules":["browser-layout"]})";
    inline constexpr const char *kAsksForNothing = R"({"version":1,"modules":[]})";

    inline MemoryAssets rowAssets(std::optional<std::string> manifest = std::nullopt) {
        std::map<std::string, std::string> files{{creact::asset_names::kBundle, kRowBundle}};
        if (manifest) files[creact::asset_names::kModules] = *manifest;

        return MemoryAssets(std::move(files));
    }

    inline creact::Host::CreateInfo bareInfo(creact::IAssetSource *assets, creact::IBridgeRouter *router) {
        creact::Host::CreateInfo info = hostInfo(assets, router);
        info.modules.clear();

        return info;
    }

    inline std::string secondChildOrigin(creact::Host &host, RecordingRouter &router) {
        settle(host);
        host.pushEvent("{}");
        settle(host);

        return router.last();
    }
}

#endif
