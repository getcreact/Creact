#include "modules/module_manifest.h"

#include "assets/asset_names.h"
#include "core/json_tree.h"

namespace creact {
    namespace {
        std::string problem(std::string_view what) {
            return std::string(asset_names::kModules) + " " + std::string(what);
        }

        bool fail(std::string_view what, std::string *error) {
            if (error) *error = problem(what);

            return false;
        }

        bool readVersion(const JsonNode &root, std::string *error) {
            const JsonNode *version = root.field("version");
            if (!version || !version->is(JsonNode::Kind::Number)) return fail("has no numeric \"version\"", error);

            if (version->number == kModuleManifestVersion) return true;

            return fail("has a \"version\" this runtime does not read (it reads version 1)", error);
        }

        bool isModuleName(const JsonNode &item) {
            return item.is(JsonNode::Kind::String) && !item.text.empty();
        }

        bool readNames(const JsonNode &root, std::vector<std::string> &names, std::string *error) {
            const JsonNode *list = root.field("modules");
            if (!list || !list->is(JsonNode::Kind::Array)) return fail("has no \"modules\" array", error);

            for (const JsonNode &item: list->items) {
                if (!isModuleName(item)) return fail("lists something in \"modules\" that is not a module name", error);

                names.push_back(item.text);
            }

            return true;
        }
    }

    std::optional<ModuleManifest> parseModuleManifest(std::string_view json, std::string *error) {
        std::string parseError;
        const std::optional<JsonNode> root = parseJsonTree(json, &parseError);
        if (!root || !root->is(JsonNode::Kind::Object)) {
            fail(parseError.empty() ? "is not a JSON object" : "is not a JSON object: " + parseError, error);

            return std::nullopt;
        }

        ModuleManifest manifest;
        if (!readVersion(*root, error) || !readNames(*root, manifest.modules, error)) return std::nullopt;

        return manifest;
    }
}
