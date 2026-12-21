#include "host/host_modules.h"

#include "assets/asset_names.h"
#include "modules/module_manifest.h"
#include "modules/module_selection.h"

#include <algorithm>
#include <optional>
#include <utility>

namespace creact {
    namespace {
        std::vector<std::string> sortedUnique(std::vector<std::string> names) {
            std::ranges::sort(names);
            const auto [first, last] = std::ranges::unique(names);
            names.erase(first, last);

            return names;
        }

        std::string listed(const std::vector<std::string> &names) {
            std::string out = "[";
            for (const std::string &name: names) out += (out.size() > 1 ? ", " : "") + name;

            return out + "]";
        }

        std::string missingManifestMessage() {
            return std::string("no ") + asset_names::kModules +
                   " beside the bundle, so none of the host's available modules were installed";
        }

        std::string changedManifestMessage(const std::vector<std::string> &now,
                                           const std::vector<std::string> &before) {
            return std::string("hot reload: ") + asset_names::kModules + " now asks for " + listed(now) +
                   " but the host was created with " + listed(before) +
                   "; modules install when the host is created, so recreate the host to change them";
        }

        std::optional<ModuleManifest> readManifest(const HostAssets &assets, std::string *error) {
            const std::optional<std::string> json = assets.read(asset_names::kModules);
            if (!json) return ModuleManifest{};

            return parseModuleManifest(*json, error);
        }

        std::vector<Module> offeredModules(const Host::CreateInfo &info) {
            std::vector<Module> offered = info.modules;
            offered.insert(offered.end(), info.availableModules.begin(), info.availableModules.end());

            return offered;
        }
    }

    bool HostModules::install(const Host::CreateInfo &info, const HostAssets &assets, ModuleHooks &hooks,
                              LastError &notes, std::string *error) {
        std::vector<Module> chosen = info.modules;
        if (!chooseModules(info, assets, notes, chosen, error)) {
            return false;
        }

        for (const Module module: chosen) installed_.install(module, hooks);

        return true;
    }

    bool HostModules::chooseModules(const Host::CreateInfo &info, const HostAssets &assets, LastError &notes,
                                    std::vector<Module> &chosen, std::string *error) {
        return hasNoNullModule(info.modules, "modules", error) &&
               hasNoNullModule(info.availableModules, "availableModules", error) &&
               addManifestPicks(info, assets, notes, chosen, error);
    }

    bool HostModules::addManifestPicks(const Host::CreateInfo &info, const HostAssets &assets, LastError &notes,
                                       std::vector<Module> &chosen, std::string *error) {
        const std::optional<std::string> json = assets.read(asset_names::kModules);
        if (!json) {
            if (!info.availableModules.empty()) notes.record(missingManifestMessage());

            return true;
        }

        const std::optional<ModuleManifest> manifest = parseModuleManifest(*json, error);
        if (!manifest) return false;

        manifestNames_ = sortedUnique(manifest->modules);

        return pickFromManifest(*manifest, offeredModules(info), spelling_, chosen, error);
    }

    void HostModules::checkReloadedManifest(const HostAssets &assets, LastError &notes) const {
        std::string error;
        const std::optional<ModuleManifest> manifest = readManifest(assets, &error);
        if (!manifest) {
            notes.record("hot reload: " + error);

            return;
        }

        const std::vector<std::string> now = sortedUnique(manifest->modules);
        if (now != manifestNames_) notes.record(changedManifestMessage(now, manifestNames_));
    }
}
