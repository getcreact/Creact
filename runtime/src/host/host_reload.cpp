#include "host/host_reload.h"

#include "assets/asset_names.h"
#include "diagnostics/log.h"

#include <chrono>
#include <optional>
#include <utility>

namespace creact {
    void HostReload::wireWatcher(const std::string &assetsRoot) {
        for (const char *name: asset_names::kHotReloadWatched) watcher_.watch(assetsRoot + "/" + name);
        watcher_.resetThrottle();
    }

    void HostReload::pollWatcher() {
        std::optional<std::string> changedPath = watcher_.poll();
        if (!changedPath) return;

        pendingChangedPath_ = std::move(*changedPath);
        pending_ = true;
    }

    bool HostReload::perform(const std::function<bool()> &rebuild) {
        const auto t0 = std::chrono::steady_clock::now();
        const std::string changed = std::exchange(pendingChangedPath_, {});
        CREACT_LOG_INFO("hot reload: detected change in %s, remounting",
                        changed.empty() ? "(manual)" : changed.c_str());

        if (!rebuild()) return false;

        ++count_;
        const auto t1 = std::chrono::steady_clock::now();
        const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
        CREACT_LOG_INFO("hot reload: complete (took %dms)", static_cast<int>(ms));

        return true;
    }
}
