#include "creact/texture_resolver.hpp"

#include <utility>

namespace creact {
    TextureResolver::TextureResolver(std::unique_ptr<TextureUploader> uploader, bool cacheFailures)
        : uploader_(std::move(uploader)), cacheFailures_(cacheFailures) {
    }

    TextureResolver::~TextureResolver() {
        invalidateAll();
    }

    uintptr_t TextureResolver::resolve(const std::string &asset) {
        if (asset.empty()) return 0;

        std::lock_guard<std::mutex> lock(mu_);
        auto it = cache_.find(asset);
        if (it != cache_.end()) return it->second;

        const uintptr_t handle = uploader_->upload(asset);
        if (handle != 0 || cacheFailures_) cache_.emplace(asset, handle);

        return handle;
    }

    void TextureResolver::invalidate(const std::string &asset) {
        std::lock_guard<std::mutex> lock(mu_);
        auto it = cache_.find(asset);
        if (it == cache_.end()) return;

        if (it->second != 0) uploader_->destroy(it->second);

        cache_.erase(it);
    }

    void TextureResolver::invalidateAll() {
        std::lock_guard<std::mutex> lock(mu_);
        for (auto &entry: cache_) {
            if (entry.second != 0) uploader_->destroy(entry.second);
        }
        cache_.clear();
    }

    void TextureResolver::forgetAll() {
        std::lock_guard<std::mutex> lock(mu_);
        cache_.clear();
    }

    std::size_t TextureResolver::cachedCount() const {
        std::lock_guard<std::mutex> lock(mu_);

        return cache_.size();
    }

    bool TextureResolver::cachesFailures() const {
        return cacheFailures_;
    }
}
