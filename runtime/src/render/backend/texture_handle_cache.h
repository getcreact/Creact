#ifndef CREACT_RENDER_BACKEND_TEXTURE_HANDLE_CACHE_H
#define CREACT_RENDER_BACKEND_TEXTURE_HANDLE_CACHE_H

#include "core/string_hash.h"

#include <functional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>

namespace creact {
    template<typename Handle>
    class TextureHandleCache {
    public:
        template<typename Resolve>
        Handle get(std::string_view asset, Resolve &&resolve) {
            auto it = handles_.find(asset);
            if (it != handles_.end()) return it->second;

            std::string key(asset);
            const Handle handle = resolve(key);
            if (handle) handles_.emplace(std::move(key), handle);

            return handle;
        }

        void forget(const std::string &asset) { handles_.erase(asset); }

        void clear() { handles_.clear(); }

    private:
        std::unordered_map<std::string, Handle, StringHash, std::equal_to<>> handles_;
    };
}

#endif
