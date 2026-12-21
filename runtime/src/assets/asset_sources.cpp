#include "assets/asset_sources.h"

#include "core/utf8_path.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <system_error>
#include <utility>

namespace creact {
    FilesystemAssetSource::FilesystemAssetSource(std::string root) : root_(std::move(root)) {
    }

    std::string joinAssetPath(std::string_view dir, std::string_view leaf) {
        std::string path(dir);
        if (!path.empty() && path.back() != '/' && path.back() != '\\') path += '/';

        path += leaf;

        return path;
    }

    namespace {
        bool staysInsideRoot(std::string_view relPath) {
            const std::filesystem::path path = pathFromUtf8(relPath);
            if (path.has_root_name() || path.has_root_directory()) return false;

            return std::ranges::none_of(path, [](const std::filesystem::path &part) { return part == ".."; });
        }
    }

    std::optional<std::string> FilesystemAssetSource::resolve(const std::string &relPath) const {
        if (root_.empty()) return relPath;

        if (!staysInsideRoot(relPath)) return std::nullopt;

        if (relPath.empty()) return root_;

        return joinAssetPath(root_, relPath);
    }

    bool FilesystemAssetSource::read(const std::string &relPath, std::vector<uint8_t> &out) const {
        out.clear();
        const std::optional<std::string> path = resolve(relPath);
        if (!path) return false;

        std::ifstream f(pathFromUtf8(*path), std::ios::binary);
        if (!f) return false;

        f.seekg(0, std::ios::end);
        const std::streamoff n = f.tellg();
        if (n <= 0) return false;

        f.seekg(0, std::ios::beg);
        out.resize(size_t(n));
        if (f.read(reinterpret_cast<char *>(out.data()), n)) return true;

        out.clear();

        return false;
    }

    bool FilesystemAssetSource::exists(const std::string &relPath) const {
        const std::optional<std::string> path = resolve(relPath);
        std::error_code ec;

        return path && std::filesystem::is_regular_file(pathFromUtf8(*path), ec);
    }

    bool FilesystemAssetSource::list(const std::string &relDir, std::vector<std::string> &out) const {
        const std::optional<std::string> resolved = resolve(relDir);
        if (!resolved) return false;

        const std::filesystem::path dir = pathFromUtf8(*resolved);
        std::error_code ec;
        if (!std::filesystem::is_directory(dir, ec)) return false;

        std::string prefix = relDir;
        if (!prefix.empty() && prefix.back() != '/') prefix += '/';

        for (const auto &entry: std::filesystem::directory_iterator(dir, ec)) {
            if (!entry.is_regular_file(ec)) continue;

            out.push_back(prefix + utf8FromPath(entry.path().filename()));
        }

        return true;
    }

    AssetSourceRef::AssetSourceRef(std::string assetsRoot, const IAssetSource *source)
        : source_(source), fallback_(std::move(assetsRoot)) {
    }

    bool AssetSourceRef::read(const std::string &relPath, std::vector<uint8_t> &out) const {
        return active().read(relPath, out);
    }

    bool AssetSourceRef::exists(const std::string &relPath) const {
        return active().exists(relPath);
    }

    bool AssetSourceRef::list(const std::string &relDir, std::vector<std::string> &out) const {
        return active().list(relDir, out);
    }

    const IAssetSource &AssetSourceRef::active() const {
        if (source_) return *source_;

        return fallback_;
    }
}
