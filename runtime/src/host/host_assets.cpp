#include "host/host_assets.h"

#include "assets/asset_names.h"
#include "core/ascii.h"
#include "diagnostics/log.h"

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace creact {
    namespace {
        void normalizeJSONObject(std::string &json, const char *label) {
            size_t lo = 0;
            size_t hi = json.size();
            while (lo < hi && isAsciiSpace(json[lo])) lo++;
            while (hi > lo && isAsciiSpace(json[hi - 1])) hi--;
            if (lo < hi && json[lo] == '{' && json[hi - 1] == '}') return;

            CREACT_LOG_WARN("%s malformed, injecting {}", label);
            json = "{}";
        }

        bool storeJSONObject(std::optional<std::string> json, std::string &out, const char *label) {
            if (!json) {
                out.clear();

                return false;
            }

            out = std::move(*json);

            normalizeJSONObject(out, label);

            return true;
        }

        template<typename Table>
        TableLoad parseTable(Table &table, std::string_view json, std::string *parseError) {
            return table.loadFromJSON(json, parseError) ? TableLoad::Loaded : TableLoad::Malformed;
        }
    }

    HostAssets::HostAssets(std::string assetsRoot, const IAssetSource &source)
        : assetsRoot_(std::move(assetsRoot)), source_(source) {
    }

    std::optional<std::string> HostAssets::read(const char *relPath) const {
        std::vector<uint8_t> bytes;
        if (!source_.read(relPath, bytes) || bytes.empty()) return std::nullopt;

        return std::string(reinterpret_cast<const char *>(bytes.data()), bytes.size());
    }

    TableLoad HostAssets::loadStyleTable(std::string *parseError) {
        std::optional<std::string> json = read(asset_names::kStyles);
        if (!json) {
            CREACT_LOG_WARN("no %s under %s, running without a style table", asset_names::kStyles, assetsRoot_.c_str());
            stylesJSON_.clear();
            styleTable_.clear();

            return TableLoad::Missing;
        }

        stylesJSON_ = std::move(*json);

        return parseTable(styleTable_, stylesJSON_, parseError);
    }

    TableLoad HostAssets::loadKeyframeTable(std::string *parseError) {
        std::optional<std::string> json = read(asset_names::kKeyframes);
        if (!json) {
            keyframesJSON_.clear();
            keyframeTable_.clear();

            return TableLoad::Missing;
        }

        keyframesJSON_ = std::move(*json);

        return parseTable(keyframeTable_, keyframesJSON_, parseError);
    }

    bool HostAssets::loadVarsJSON() {
        return storeJSONObject(read(asset_names::kVars), varsJSON_, asset_names::kVars);
    }

    bool HostAssets::loadMqJSON() {
        return storeJSONObject(read(asset_names::kMediaQueries), mqJSON_, asset_names::kMediaQueries);
    }
}
