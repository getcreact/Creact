#ifndef CREACT_TEXTURE_RESOLVER_HPP
#define CREACT_TEXTURE_RESOLVER_HPP

#include "creact/export.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>

namespace creact {
    class CREACT_API TextureUploader {
    public:
        virtual ~TextureUploader() = default;

        virtual uintptr_t upload(const std::string &asset) = 0;

        virtual void destroy(uintptr_t handle) = 0;
    };

    class CREACT_API TextureResolver {
    public:
        explicit TextureResolver(std::unique_ptr<TextureUploader> uploader, bool cacheFailures = true);

        virtual ~TextureResolver();

        TextureResolver(const TextureResolver &) = delete;

        TextureResolver &operator=(const TextureResolver &) = delete;

        uintptr_t resolve(const std::string &asset);

        void invalidate(const std::string &asset);

        void invalidateAll();

        void forgetAll();

        std::size_t cachedCount() const;

        bool cachesFailures() const;

    private:
        mutable std::mutex mu_;
        std::unique_ptr<TextureUploader> uploader_;
        std::unordered_map<std::string, uintptr_t> cache_;
        bool cacheFailures_;
    };
}

#endif
