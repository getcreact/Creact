#include "bundle_files.h"

#include <filesystem>

namespace creact::smoke {
    namespace {
        const char *blobExtensionFor(SDL_GPUShaderFormat formats) {
            if (formats & SDL_GPU_SHADERFORMAT_SPIRV) return "spv";

            if (formats & SDL_GPU_SHADERFORMAT_DXIL) return "dxil";

            if (formats & SDL_GPU_SHADERFORMAT_MSL) return "msl";

            if (formats & SDL_GPU_SHADERFORMAT_DXBC) return "dxbc";

            if (formats & SDL_GPU_SHADERFORMAT_METALLIB) return "metallib";

            return nullptr;
        }

        bool fileExists(const std::filesystem::path &file) {
            std::error_code ec;

            return std::filesystem::exists(file, ec);
        }
    }

    bool bundlePresent(const std::string &assetsRoot) {
        return fileExists(std::filesystem::path(assetsRoot) / "app.bundle.js");
    }

    bool shaderBlobsPresent(SDL_GPUDevice *device, const std::string &assetsRoot) {
        if (!device) return false;

        const char *extension = blobExtensionFor(SDL_GetGPUShaderFormats(device));
        if (!extension) return false;

        return fileExists(std::filesystem::path(assetsRoot) / "shaders" / (std::string("box.vert.") + extension));
    }
}
