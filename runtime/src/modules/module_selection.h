#ifndef CREACT_MODULES_MODULE_SELECTION_H
#define CREACT_MODULES_MODULE_SELECTION_H

#include "creact/creact.hpp"
#include "modules/module_manifest.h"

#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace creact {
    enum class ModuleSpelling { Cxx, C };

    std::string moduleTargetName(std::string_view name);

    std::string moduleCxxFunctionName(std::string_view name);

    bool hasNoNullModule(std::span<const Module> modules, std::string_view field, std::string *error = nullptr);

    bool pickFromManifest(const ModuleManifest &manifest, std::span<const Module> offered, ModuleSpelling spelling,
                          std::vector<Module> &picked, std::string *error = nullptr);
}

#endif
