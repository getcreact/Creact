#ifndef CREACT_HOST_HOST_FACTORY_H
#define CREACT_HOST_HOST_FACTORY_H

#include "creact/creact.hpp"

#include "host/api_guard.h"
#include "modules/module_selection.h"

#include <memory>
#include <string>
#include <utility>

namespace creact {
    creact_host *createHost(Host::CreateInfo info, std::unique_ptr<IBridgeRouter> ownedRouter = {},
                            std::unique_ptr<IAssetSource> ownedAssets = {}, const std::string &conventionProblems = {},
                            ModuleSpelling moduleSpelling = ModuleSpelling::Cxx) noexcept;

    void destroyHost(creact_host *host);

    void recordCreateFailure(const std::string &reason) noexcept;

    const char *lastCreateFailure() noexcept;

    template<typename Fn>
    creact_host *guardedCreate(Fn &&fn) noexcept {
        try {
            return std::forward<Fn>(fn)();
        } catch (...) {
            try {
                recordCreateFailure("creact_host_create threw: " + describeCurrentException());
            } catch (...) {
            }
        }

        return nullptr;
    }
}

#endif
