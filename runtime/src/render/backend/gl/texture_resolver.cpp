#include "creact/gl_texture_resolver.hpp"

#include "assets/asset_sources.h"
#include "render/backend/gl/gl_api.h"
#include "render/image_decode.h"

#include <memory>
#include <utility>

namespace creact {
    namespace {
        class GlUploader final : public TextureUploader {
        public:
            explicit GlUploader(AssetSourceRef assets) : assets_(std::move(assets)) {}

            void destroy(uintptr_t handle) override {
                if (handle == 0) return;

                const GLuint name = GLuint(handle);
                glDeleteTextures(1, &name);
            }

            uintptr_t upload(const std::string &asset) override {
                const DecodedImage image = decodeImageOrWarn(assets_, asset);
                if (!image) return 0;

                GLuint name = 0;
                glGenTextures(1, &name);
                glBindTexture(GL_TEXTURE_2D, name);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
                glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
                glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, GLsizei(image.width), GLsizei(image.height), 0, GL_RGBA,
                             GL_UNSIGNED_BYTE, image.pixels.get());

                return uintptr_t(name);
            }

        private:
            AssetSourceRef assets_;
        };
    }

    GlTextureResolver::GlTextureResolver(const IAssetSource *assets, bool cacheFailures)
        : TextureResolver(std::make_unique<GlUploader>(AssetSourceRef(std::string(), assets)), cacheFailures) {
    }

    GlTextureResolver::GlTextureResolver(std::string assetsRoot, bool cacheFailures)
        : TextureResolver(std::make_unique<GlUploader>(AssetSourceRef(std::move(assetsRoot))), cacheFailures) {
    }

    unsigned int GlTextureResolver::texture(const std::string &asset) {
        return static_cast<unsigned int>(resolve(asset));
    }

    std::function<uintptr_t(const std::string &)> GlTextureResolver::callback() {
        return [this](const std::string &asset) -> uintptr_t { return resolve(asset); };
    }
}
