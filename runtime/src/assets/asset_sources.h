#ifndef CREACT_ASSETS_ASSET_SOURCES_H
#define CREACT_ASSETS_ASSET_SOURCES_H

#include "creact/assets.hpp"

#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace creact {
    std::string joinAssetPath(std::string_view dir, std::string_view leaf);

    class FilesystemAssetSource final : public IAssetSource {
    public:
        FilesystemAssetSource() = default;

        explicit FilesystemAssetSource(std::string root);

        bool read(const std::string &relPath, std::vector<uint8_t> &out) const override;

        bool exists(const std::string &relPath) const override;

        bool list(const std::string &relDir, std::vector<std::string> &out) const override;

    private:
        std::optional<std::string> resolve(const std::string &relPath) const;

        std::string root_;
    };

    class AssetSourceRef final : public IAssetSource {
    public:
        AssetSourceRef() = default;

        explicit AssetSourceRef(std::string assetsRoot, const IAssetSource *source = nullptr);

        void setSource(const IAssetSource *source) { source_ = source; }

        bool read(const std::string &relPath, std::vector<uint8_t> &out) const override;

        bool exists(const std::string &relPath) const override;

        bool list(const std::string &relDir, std::vector<std::string> &out) const override;

    private:
        const IAssetSource &active() const;

        const IAssetSource *source_ = nullptr;
        FilesystemAssetSource fallback_;
    };
}

#endif
