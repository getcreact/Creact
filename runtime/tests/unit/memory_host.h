#ifndef CREACT_TESTS_UNIT_MEMORY_HOST_H
#define CREACT_TESTS_UNIT_MEMORY_HOST_H

#include "creact/creact.hpp"
#include "creact/modules/browser_layout.hpp"

#include <functional>
#include <map>
#include <mutex>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace creact::test {
    inline constexpr const char *kEchoBundle = "__cr_native.subscribe(function (e) { __cr_native.dispatch(e); });";

    inline constexpr const char *kViewportBundle =
        "__cr_native.subscribe(function () { __cr_native.dispatch(JSON.stringify(globalThis.__cr_viewport)); });";

    class MemoryAssets final : public creact::IAssetSource {
    public:
        explicit MemoryAssets(std::map<std::string, std::string> files) : files_(std::move(files)) {}

        bool read(const std::string &relPath, std::vector<uint8_t> &out) const override {
            out.clear();
            const auto it = files_.find(relPath);
            if (it == files_.end()) return false;

            out.assign(it->second.begin(), it->second.end());

            return !out.empty();
        }

        bool exists(const std::string &relPath) const override { return files_.contains(relPath); }

    private:
        std::map<std::string, std::string> files_;
    };

    class RecordingRouter final : public creact::IBridgeRouter {
    public:
        void onDispatch(std::string_view json) override {
            std::lock_guard<std::mutex> lock(mu_);
            dispatched_.emplace_back(json);
        }

        void onQuery(std::string, std::string, std::function<void(bool, std::string)> done) override {
            done(false, "unused");
        }

        size_t count() const {
            std::lock_guard<std::mutex> lock(mu_);

            return dispatched_.size();
        }

        std::string last() const {
            std::lock_guard<std::mutex> lock(mu_);

            return dispatched_.empty() ? std::string() : dispatched_.back();
        }

    private:
        mutable std::mutex mu_;
        std::vector<std::string> dispatched_;
    };

    inline creact::Host::CreateInfo hostInfo(creact::IAssetSource *assets, creact::IBridgeRouter *router) {
        creact::Host::CreateInfo ci;
        ci.logicalWidth = 320;
        ci.logicalHeight = 240;
        ci.deviceScale = 1.0f;
        ci.assetSource = assets;
        ci.router = router;
        ci.modules = {creact::browserLayout()};

        return ci;
    }

    inline creact::Host::CreateInfo brokenHostInfo() {
        creact::Host::CreateInfo ci;
        ci.logicalWidth = 320;
        ci.logicalHeight = 240;
        ci.deviceScale = 1.0f;
        ci.assetsRoot = "creact-unit-tests/no-such-assets-root";

        return ci;
    }

    inline void settle(creact::Host &host) {
        host.tick(1.0f / 60.0f);
    }

    inline std::string viewportAfter(creact::Host &host, RecordingRouter &router) {
        host.pushEvent("{}");
        settle(host);

        return router.last();
    }
}

#endif
