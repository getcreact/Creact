#ifndef CREACT_MODULES_INSTALLED_MODULES_H
#define CREACT_MODULES_INSTALLED_MODULES_H

#include "creact/creact.hpp"
#include "modules/module_hooks.h"

#include <string>
#include <string_view>
#include <vector>

namespace creact {
    class InstalledModules {
    public:
        bool install(Module module, ModuleHooks &hooks);

        bool has(std::string_view name) const;

    private:
        std::vector<std::string> names_;
    };
}

#endif
