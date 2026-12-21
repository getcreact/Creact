#ifndef CREACT_HOST_C_ADAPTERS_H
#define CREACT_HOST_C_ADAPTERS_H

#include "creact/creact.hpp"

#include <functional>
#include <string>
#include <string_view>
#include <vector>

namespace creact {
    class CRouterAdapter final : public IBridgeRouter {
    public:
        explicit CRouterAdapter(const creact_bridge_router &router) : router_(router) {}

        void onDispatch(std::string_view json) override;

        void onQuery(std::string name, std::string payload, std::function<void(bool, std::string)> done) override;

    private:
        creact_bridge_router router_;
    };

    class CAssetSourceAdapter final : public IAssetSource {
    public:
        explicit CAssetSourceAdapter(const creact_asset_source &source) : source_(source) {}

        bool read(const std::string &relPath, std::vector<uint8_t> &out) const override;

        bool exists(const std::string &relPath) const override;

        bool list(const std::string &relDir, std::vector<std::string> &out) const override;

    private:
        creact_asset_source source_;
    };
}

#endif
