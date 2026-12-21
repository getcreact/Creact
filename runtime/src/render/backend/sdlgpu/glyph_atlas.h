#ifndef CREACT_RENDER_BACKEND_SDLGPU_GLYPH_ATLAS_H
#define CREACT_RENDER_BACKEND_SDLGPU_GLYPH_ATLAS_H

#include "render/backend/text/font_atlas.h"

#include <SDL3/SDL_gpu.h>

#include <array>
#include <cstdint>

namespace creact {
    class SdlGpuGlyphAtlas final : public FontAtlas {
    public:
        ~SdlGpuGlyphAtlas() override;

        void attach(SDL_GPUDevice *device) { device_ = device; }

        void detach();

        void flushUploads(SDL_GPUCommandBuffer *cmd);

        std::array<SDL_GPUTextureSamplerBinding, 2> samplerBindings() const;

    protected:
        bool ensureAtlasStorage(AtlasPageKind kind, const AtlasPage &page) override;

        bool uploadAtlas(const AtlasUpload &upload) override;

        void releasePageStorage(AtlasPageKind kind) override;

    private:
        struct GpuPage {
            SDL_GPUTexture *texture = nullptr;
            SDL_GPUSampler *sampler = nullptr;
            int64_t bytes = 0;
        };

        const GpuPage &pageOf(AtlasPageKind kind) const { return pages_[size_t(kind)]; }

        SDL_GPUDevice *device_ = nullptr;
        std::array<GpuPage, 2> pages_{};
        SDL_GPUCommandBuffer *uploadCmd_ = nullptr;
    };
}

#endif
