#ifndef CREACT_MODULES_MODULE_MANIFEST_H
#define CREACT_MODULES_MODULE_MANIFEST_H

#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace creact {
    inline constexpr double kModuleManifestVersion = 1;

    struct ModuleManifest {
        std::vector<std::string> modules;
    };

    std::optional<ModuleManifest> parseModuleManifest(std::string_view json, std::string *error = nullptr);
}

#endif
