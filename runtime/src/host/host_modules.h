#ifndef CREACT_HOST_HOST_MODULES_H
#define CREACT_HOST_HOST_MODULES_H

#include "creact/creact.hpp"

#include "host/host_assets.h"
#include "host/last_error.h"
#include "modules/installed_modules.h"
#include "modules/module_hooks.h"
#include "modules/module_selection.h"

#include <string>
#include <vector>

namespace creact {
    class HostModules {
    public:
        bool install(const Host::CreateInfo &info, const HostAssets &assets, ModuleHooks &hooks, LastError &notes,
                     std::string *error);

        void checkReloadedManifest(const HostAssets &assets, LastError &notes) const;

        void setSpelling(ModuleSpelling spelling) { spelling_ = spelling; }

    private:
        bool chooseModules(const Host::CreateInfo &info, const HostAssets &assets, LastError &notes,
                           std::vector<Module> &chosen, std::string *error);

        bool addManifestPicks(const Host::CreateInfo &info, const HostAssets &assets, LastError &notes,
                              std::vector<Module> &chosen, std::string *error);

        InstalledModules installed_;
        std::vector<std::string> manifestNames_;
        ModuleSpelling spelling_ = ModuleSpelling::Cxx;
    };
}

#endif
