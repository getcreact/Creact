#ifndef CREACT_RENDER_BACKEND_SDLGPU_SHADER_LOADER_H
#define CREACT_RENDER_BACKEND_SDLGPU_SHADER_LOADER_H

#include <cstdint>

typedef struct SDL_GPUDevice SDL_GPUDevice;
typedef struct SDL_GPUShader SDL_GPUShader;

namespace creact {
    class IAssetSource;

    enum class ShaderStage : uint8_t {
        Vertex,
        Fragment,
    };

    struct ShaderRequest {
        const char *name = nullptr;
        ShaderStage stage = ShaderStage::Vertex;
        uint32_t numUniformBuffers = 0;
        uint32_t numSamplers = 0;
        const char *assetsRoot = nullptr;
        IAssetSource *assetSource = nullptr;
    };

    const char *shaderBlobExtension(SDL_GPUDevice *device);

    SDL_GPUShader *loadShader(SDL_GPUDevice *device, const ShaderRequest &req);
}

#endif
