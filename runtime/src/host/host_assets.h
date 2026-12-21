#ifndef CREACT_HOST_HOST_ASSETS_H
#define CREACT_HOST_HOST_ASSETS_H

#include "creact/assets.hpp"

#include "render/style/animation/keyframes.h"
#include "render/style/style_table.h"

#include <optional>
#include <string>

namespace creact {
    enum class TableLoad { Loaded, Missing, Malformed };

    class HostAssets {
    public:
        HostAssets(std::string assetsRoot, const IAssetSource &source);

        std::optional<std::string> read(const char *relPath) const;

        TableLoad loadStyleTable(std::string *parseError);

        TableLoad loadKeyframeTable(std::string *parseError);

        bool loadVarsJSON();

        bool loadMqJSON();

        StyleTable &styleTable() { return styleTable_; }

        KeyframeTable &keyframeTable() { return keyframeTable_; }

        const std::string &stylesJSON() const { return stylesJSON_; }

        const std::string &varsJSON() const { return varsJSON_; }

        const std::string &mqJSON() const { return mqJSON_; }

        const std::string &keyframesJSON() const { return keyframesJSON_; }

    private:
        std::string assetsRoot_;
        const IAssetSource &source_;
        StyleTable styleTable_;
        KeyframeTable keyframeTable_;
        std::string stylesJSON_;
        std::string varsJSON_;
        std::string mqJSON_;
        std::string keyframesJSON_;
    };
}

#endif
