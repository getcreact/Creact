#include "creact/assets.hpp"

#if defined(__ANDROID__)

#include <android/asset_manager.h>

#include <memory>
#include <string>
#include <vector>

namespace creact {
    namespace {
        using AssetHandle = std::unique_ptr<AAsset, decltype(&AAsset_close)>;
        using AssetDirHandle = std::unique_ptr<AAssetDir, decltype(&AAssetDir_close)>;

        bool readFully(AAsset *asset, std::vector<uint8_t> &out) {
            size_t got = 0;
            while (got < out.size()) {
                const int n = AAsset_read(asset, out.data() + got, out.size() - got);
                if (n <= 0) return false;

                got += size_t(n);
            }

            return true;
        }

        class AndroidAssetSource final : public IAssetSource {
        public:
            explicit AndroidAssetSource(AAssetManager *manager) : manager_(manager) {}

            bool read(const std::string &relPath, std::vector<uint8_t> &out) const override {
                out.clear();
                const AssetHandle asset = openAsset(relPath, AASSET_MODE_STREAMING);
                if (!asset) return false;

                const off64_t size = AAsset_getLength64(asset.get());
                if (size <= 0) return false;

                out.resize(size_t(size));
                if (readFully(asset.get(), out)) return true;

                out.clear();

                return false;
            }

            bool exists(const std::string &relPath) const override {
                return openAsset(relPath, AASSET_MODE_UNKNOWN) != nullptr;
            }

            bool list(const std::string &relDir, std::vector<std::string> &out) const override {
                const AssetDirHandle dir(AAssetManager_openDir(manager_, relDir.c_str()), &AAssetDir_close);
                if (!dir) return false;

                std::string prefix = relDir;
                if (!prefix.empty() && prefix.back() != '/') prefix += '/';

                while (const char *name = AAssetDir_getNextFileName(dir.get())) out.push_back(prefix + name);

                return true;
            }

        private:
            AssetHandle openAsset(const std::string &relPath, int mode) const {
                return AssetHandle(AAssetManager_open(manager_, relPath.c_str(), mode), &AAsset_close);
            }

            AAssetManager *manager_;
        };
    }

    std::unique_ptr<IAssetSource> makeAndroidAssetSource(AAssetManager *manager) {
        if (!manager) return nullptr;

        return std::make_unique<AndroidAssetSource>(manager);
    }
}

#endif
