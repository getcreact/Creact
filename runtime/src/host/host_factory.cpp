#include "host/host_factory.h"

#include "diagnostics/log.h"
#include "host/host_impl.h"

#include <utility>

namespace creact {
    namespace {
        thread_local std::string t_createFailure;
    }

    void recordCreateFailure(const std::string &reason) noexcept {
        try {
            CREACT_LOG_ERROR("creact_host_create failed: %s", reason.c_str());
            t_createFailure = reason;
        } catch (...) {
        }
    }

    const char *lastCreateFailure() noexcept {
        return t_createFailure.c_str();
    }

    void destroyHost(creact_host *host) {
        delete host;
    }

    creact_host *createHost(Host::CreateInfo info, std::unique_ptr<IBridgeRouter> ownedRouter,
                            std::unique_ptr<IAssetSource> ownedAssets, const std::string &conventionProblems,
                            ModuleSpelling moduleSpelling) noexcept {
        t_createFailure.clear();

        return guardedCreate([&] {
            auto host = std::make_unique<creact_host>(std::move(info));
            host->adoptRouter(std::move(ownedRouter));
            host->adoptAssetSource(std::move(ownedAssets));
            host->setModuleSpelling(moduleSpelling);
            if (!conventionProblems.empty()) {
                host->recordFailure("creact_host_create_info.conventions: " + conventionProblems);
            }
            host->initialize();

            return host.release();
        });
    }
}
