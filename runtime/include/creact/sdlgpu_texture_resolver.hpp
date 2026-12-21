#ifndef CREACT_SDLGPU_TEXTURE_RESOLVER_HPP
#define CREACT_SDLGPU_TEXTURE_RESOLVER_HPP

#include "creact/assets.hpp"
#include "creact/export.h"
#include "creact/texture_resolver.hpp"

#include <functional>
#include <string>

struct SDL_GPUDevice;
struct SDL_GPUTexture;

namespace creact {
    class CREACT_API SdlGpuTextureResolver final : public TextureResolver {
    public:
        SdlGpuTextureResolver(SDL_GPUDevice *device, const IAssetSource *assets, bool cacheFailures = true);

        SdlGpuTextureResolver(SDL_GPUDevice *device, std::string assetsRoot, bool cacheFailures = true);

        SDL_GPUTexture *texture(const std::string &asset);

        std::function<void *(const std::string &)> callback();
    };
}

#endif
