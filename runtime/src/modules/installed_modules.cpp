#include "modules/installed_modules.h"

#include "modules/module.h"

#include <algorithm>

namespace creact {
    bool InstalledModules::install(Module module, ModuleHooks &hooks) {
        if (has(module.name())) return false;

        module.raw()->install(hooks);
        names_.emplace_back(module.name());

        return true;
    }

    bool InstalledModules::has(std::string_view name) const {
        return std::ranges::find(names_, name) != names_.end();
    }
}
