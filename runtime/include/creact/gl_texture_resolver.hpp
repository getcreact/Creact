#ifndef CREACT_GL_TEXTURE_RESOLVER_HPP
#define CREACT_GL_TEXTURE_RESOLVER_HPP

#include "creact/assets.hpp"
#include "creact/export.h"
#include "creact/texture_resolver.hpp"

#include <cstdint>
#include <functional>
#include <string>

namespace creact {
    class CREACT_API GlTextureResolver final : public TextureResolver {
    public:
        explicit GlTextureResolver(const IAssetSource *assets, bool cacheFailures = true);

        explicit GlTextureResolver(std::string assetsRoot, bool cacheFailures = true);

        unsigned int texture(const std::string &asset);

        std::function<uintptr_t(const std::string &)> callback();
    };
}

#endif
