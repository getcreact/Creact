#ifndef CREACT_RENDER_BACKEND_TEXTURE_TOKENS_H
#define CREACT_RENDER_BACKEND_TEXTURE_TOKENS_H

#include "core/string_hash.h"

#include <cstdint>
#include <functional>
#include <string>
#include <string_view>
#include <unordered_map>

namespace creact {
    class TextureTokens {
    public:
        void *tokenFor(std::string_view asset) {
            if (asset.empty()) return nullptr;

            auto it = tokens_.find(asset);
            if (it == tokens_.end()) {
                it = tokens_.emplace(std::string(asset), next_++).first;
                assets_.emplace(it->second, it->first);
            }

            return reinterpret_cast<void *>(it->second);
        }

        const std::string *assetFor(void *token) const {
            auto it = assets_.find(reinterpret_cast<uintptr_t>(token));

            return it == assets_.end() ? nullptr : &it->second;
        }

        void clear() {
            tokens_.clear();
            assets_.clear();
            next_ = 1;
        }

    private:
        std::unordered_map<std::string, uintptr_t, StringHash, std::equal_to<>> tokens_;
        std::unordered_map<uintptr_t, std::string> assets_;
        uintptr_t next_ = 1;
    };
}

#endif
