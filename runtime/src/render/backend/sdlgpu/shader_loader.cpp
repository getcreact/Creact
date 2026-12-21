#include "render/backend/sdlgpu/shader_loader.h"

#include "assets/asset_names.h"
#include "assets/asset_sources.h"
#include "creact/assets.hpp"
#include "diagnostics/boot_timing.h"
#include "diagnostics/log.h"

#include <SDL3/SDL.h>

#include <optional>
#include <string>
#include <vector>

namespace creact {
    namespace {
        struct BlobFormat {
            SDL_GPUShaderFormat format;
            const char *extension;
            const char *entrypoint;
        };

        constexpr BlobFormat kBlobFormats[] = {
            {SDL_GPU_SHADERFORMAT_SPIRV, "spv", "main"},          {SDL_GPU_SHADERFORMAT_DXIL, "dxil", "main"},
            {SDL_GPU_SHADERFORMAT_MSL, "msl", "main0"},           {SDL_GPU_SHADERFORMAT_DXBC, "dxbc", "main"},
            {SDL_GPU_SHADERFORMAT_METALLIB, "metallib", "main0"},
        };

        const BlobFormat *preferredFormat(SDL_GPUDevice *device) {
            const SDL_GPUShaderFormat supported = SDL_GetGPUShaderFormats(device);
            for (const BlobFormat &f: kBlobFormats) {
                if (supported & f.format) return &f;
            }

            return nullptr;
        }

        std::optional<std::vector<uint8_t>> readFromFilesystem(const std::string &path) {
            size_t size = 0;
            void *data = SDL_LoadFile(path.c_str(), &size);
            if (!data) {
                CREACT_LOG_WARN("loadShader: %s not found (%s), pipeline disabled", path.c_str(), SDL_GetError());

                return std::nullopt;
            }

            const auto *bytes = static_cast<const uint8_t *>(data);
            std::vector<uint8_t> code(bytes, bytes + size);
            SDL_free(data);

            return code;
        }

        std::optional<std::vector<uint8_t>> readFromAssetSource(const IAssetSource &assets, const std::string &rel) {
            std::vector<uint8_t> code;
            if (assets.read(rel, code) && !code.empty()) return code;

            CREACT_LOG_WARN("loadShader: %s not in the host's asset source, pipeline disabled", rel.c_str());

            return std::nullopt;
        }

        std::optional<std::vector<uint8_t>> readBlob(const ShaderRequest &req, const std::string &rel) {
            if (req.assetSource) return readFromAssetSource(*req.assetSource, rel);

            return readFromFilesystem(joinAssetPath(req.assetsRoot ? req.assetsRoot : "", rel));
        }
    }

    const char *shaderBlobExtension(SDL_GPUDevice *device) {
        const BlobFormat *format = preferredFormat(device);

        return format ? format->extension : nullptr;
    }

    SDL_GPUShader *loadShader(SDL_GPUDevice *device, const ShaderRequest &req) {
        CREACT_BOOT_PHASE("gpu.shader_load");
        if (!device || !req.name) return nullptr;

        const BlobFormat *format = preferredFormat(device);
        if (!format) {
            CREACT_LOG_WARN("loadShader: device reports no usable shader format");

            return nullptr;
        }

        const std::string rel = joinAssetPath(asset_names::kShadersDir, req.name) + "." + format->extension;
        const std::optional<std::vector<uint8_t>> code = readBlob(req, rel);
        if (!code) return nullptr;

        SDL_GPUShaderCreateInfo info{};
        info.code_size = code->size();
        info.code = code->data();
        info.entrypoint = format->entrypoint;
        info.format = format->format;
        info.stage = req.stage == ShaderStage::Vertex ? SDL_GPU_SHADERSTAGE_VERTEX : SDL_GPU_SHADERSTAGE_FRAGMENT;
        info.num_samplers = req.numSamplers;
        info.num_uniform_buffers = req.numUniformBuffers;
        SDL_GPUShader *shader = SDL_CreateGPUShader(device, &info);
        if (!shader) CREACT_LOG_ERROR("SDL_CreateGPUShader(%s): %s", rel.c_str(), SDL_GetError());

        return shader;
    }
}
