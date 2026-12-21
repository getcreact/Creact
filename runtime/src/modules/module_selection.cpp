#include "modules/module_selection.h"

#include "assets/asset_names.h"
#include "core/ascii.h"

#include <algorithm>
#include <optional>

namespace creact {
    namespace {
        std::optional<Module> offered(std::span<const Module> available, std::string_view name) {
            const auto it = std::ranges::find(available, name, &Module::name);
            if (it == available.end()) return std::nullopt;

            return *it;
        }

        std::string headerStem(std::string_view name) {
            std::string stem(name);
            std::ranges::replace(stem, '-', '_');

            return stem;
        }

        std::string cHowToOffer(std::string_view name) {
            const std::string target = moduleTargetName(name);

            return "link " + target + " and add " + target + "() from creact/modules/" + headerStem(name) +
                   ".h to creact_host_create_info.available_modules";
        }

        std::string cxxHowToOffer(std::string_view name) {
            return "link creact::module_" + headerStem(name) + " and add " + moduleCxxFunctionName(name) +
                   "() from creact/modules/" + headerStem(name) + ".hpp to Host::CreateInfo::availableModules";
        }

        std::string notOfferedMessage(std::string_view name, ModuleSpelling spelling) {
            const std::string howToOffer = spelling == ModuleSpelling::C ? cHowToOffer(name) : cxxHowToOffer(name);

            return std::string(asset_names::kModules) + " asks for \"" + std::string(name) +
                   "\", which this host does not offer: " + howToOffer;
        }
    }

    std::string moduleTargetName(std::string_view name) {
        return "creact_module_" + headerStem(name);
    }

    std::string moduleCxxFunctionName(std::string_view name) {
        std::string function = "creact::";
        bool startsWord = false;
        for (const char c: name) {
            if (c == '-') {
                startsWord = true;

                continue;
            }

            function += startsWord ? asciiUpper(c) : c;
            startsWord = false;
        }

        return function;
    }

    bool hasNoNullModule(std::span<const Module> modules, std::string_view field, std::string *error) {
        const auto it = std::ranges::find_if(modules, [](Module module) { return module.raw() == nullptr; });
        if (it == modules.end()) return true;

        if (error) *error = std::string(field) + "[" + std::to_string(it - modules.begin()) + "] is null";

        return false;
    }

    bool pickFromManifest(const ModuleManifest &manifest, std::span<const Module> offeredModules,
                          ModuleSpelling spelling, std::vector<Module> &picked, std::string *error) {
        for (const std::string &name: manifest.modules) {
            const std::optional<Module> module = offered(offeredModules, name);
            if (!module) {
                if (error) *error = notOfferedMessage(name, spelling);

                return false;
            }

            picked.push_back(*module);
        }

        return true;
    }
}
