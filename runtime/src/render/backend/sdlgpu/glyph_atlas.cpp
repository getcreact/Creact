#include "render/backend/sdlgpu/glyph_atlas.h"

#include "diagnostics/bench_probes.h"
#include "diagnostics/log.h"

#include <SDL3/SDL.h>

#include <cstring>
#include <vector>

namespace creact {
    namespace {
        SDL_GPUTextureFormat textureFormatOf(AtlasPageKind kind) {
            return kind == AtlasPageKind::Color ? SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM : SDL_GPU_TEXTUREFORMAT_R8_UNORM;
        }

        int64_t pageBytes(const AtlasPage &page) {
            return int64_t(page.size) * page.size * page.bytesPerPixel;
        }

        SDL_GPUTexture *createAtlasTexture(SDL_GPUDevice *device, AtlasPageKind kind, const AtlasPage &page) {
            SDL_GPUTextureCreateInfo info{};
            info.type = SDL_GPU_TEXTURETYPE_2D;
            info.format = textureFormatOf(kind);
            info.usage = SDL_GPU_TEXTUREUSAGE_SAMPLER;
            info.width = Uint32(page.size);
            info.height = Uint32(page.size);
            info.layer_count_or_depth = 1;
            info.num_levels = 1;
            info.sample_count = SDL_GPU_SAMPLECOUNT_1;

            return SDL_CreateGPUTexture(device, &info);
        }

        SDL_GPUSampler *createSampler(SDL_GPUDevice *device, AtlasPageKind kind) {
            const SDL_GPUFilter filter = kind == AtlasPageKind::Color ? SDL_GPU_FILTER_LINEAR : SDL_GPU_FILTER_NEAREST;
            SDL_GPUSamplerCreateInfo info{};
            info.min_filter = filter;
            info.mag_filter = filter;
            info.mipmap_mode = SDL_GPU_SAMPLERMIPMAPMODE_NEAREST;
            info.address_mode_u = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
            info.address_mode_v = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
            info.address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;

            return SDL_CreateGPUSampler(device, &info);
        }

        Uint32 stagingBytes(const AtlasUpload &upload) {
            Uint32 total = 0;
            for (const AtlasRect &r: *upload.rects)
                total += Uint32(r.w) * Uint32(r.h) * Uint32(upload.page.bytesPerPixel);

            return total;
        }

        void stageRects(const AtlasUpload &upload, uint8_t *mapped, std::vector<Uint32> &offsets) {
            const size_t pixel = size_t(upload.page.bytesPerPixel);
            const size_t stride = size_t(upload.page.size) * pixel;
            Uint32 cursor = 0;
            for (const AtlasRect &r: *upload.rects) {
                offsets.push_back(cursor);
                const size_t row = size_t(r.w) * pixel;
                for (int y = 0; y < r.h; ++y) {
                    std::memcpy(mapped + cursor + size_t(y) * row,
                                upload.pixels + size_t(r.y + y) * stride + size_t(r.x) * pixel, row);
                }

                cursor += Uint32(row) * Uint32(r.h);
            }
        }

        void copyRects(SDL_GPUCopyPass *pass, SDL_GPUTransferBuffer *staging, SDL_GPUTexture *texture,
                       const std::vector<AtlasRect> &rects, const std::vector<Uint32> &offsets) {
            for (size_t i = 0; i < rects.size(); ++i) {
                const AtlasRect &r = rects[i];
                SDL_GPUTextureTransferInfo src{};
                src.transfer_buffer = staging;
                src.offset = offsets[i];
                src.pixels_per_row = Uint32(r.w);
                src.rows_per_layer = Uint32(r.h);
                SDL_GPUTextureRegion dst{};
                dst.texture = texture;
                dst.x = Uint32(r.x);
                dst.y = Uint32(r.y);
                dst.w = Uint32(r.w);
                dst.h = Uint32(r.h);
                dst.d = 1;
                SDL_UploadToGPUTexture(pass, &src, &dst, false);
            }
        }
    }

    SdlGpuGlyphAtlas::~SdlGpuGlyphAtlas() {
        detach();
    }

    void SdlGpuGlyphAtlas::detach() {
        unloadFonts();
        device_ = nullptr;
    }

    void SdlGpuGlyphAtlas::flushUploads(SDL_GPUCommandBuffer *cmd) {
        uploadCmd_ = cmd;
        flush();
        uploadCmd_ = nullptr;
    }

    std::array<SDL_GPUTextureSamplerBinding, 2> SdlGpuGlyphAtlas::samplerBindings() const {
        const GpuPage &alpha = pageOf(AtlasPageKind::Alpha);
        const GpuPage &color = pageOf(AtlasPageKind::Color);
        const GpuPage &colorOrAlpha = color.texture ? color : alpha;

        return {
            SDL_GPUTextureSamplerBinding{alpha.texture, alpha.sampler},
            SDL_GPUTextureSamplerBinding{colorOrAlpha.texture, colorOrAlpha.sampler}
        };
    }

    bool SdlGpuGlyphAtlas::ensureAtlasStorage(AtlasPageKind kind, const AtlasPage &page) {
        if (!device_) return false;

        GpuPage &gpu = pages_[size_t(kind)];
        gpu.texture = createAtlasTexture(device_, kind, page);
        if (gpu.texture) {
            gpu.bytes = pageBytes(page);
            CREACT_BENCH_GAUGE(GlyphAtlases, 1, gpu.bytes);
        }

        gpu.sampler = createSampler(device_, kind);
        if (gpu.texture && gpu.sampler) return true;

        CREACT_LOG_ERROR("creact: glyph atlas texture/sampler creation failed: %s", SDL_GetError());
        releasePageStorage(kind);

        return false;
    }

    bool SdlGpuGlyphAtlas::uploadAtlas(const AtlasUpload &upload) {
        SDL_GPUTexture *texture = pageOf(upload.kind).texture;
        if (!device_ || !texture || !uploadCmd_) return false;

        SDL_GPUTransferBufferCreateInfo info{};
        info.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
        info.size = stagingBytes(upload);
        SDL_GPUTransferBuffer *staging = SDL_CreateGPUTransferBuffer(device_, &info);
        auto *mapped = staging ? static_cast<uint8_t *>(SDL_MapGPUTransferBuffer(device_, staging, false)) : nullptr;
        if (!mapped) {
            CREACT_LOG_ERROR("creact: glyph atlas staging failed: %s", SDL_GetError());
            if (staging) SDL_ReleaseGPUTransferBuffer(device_, staging);

            return false;
        }

        std::vector<Uint32> offsets;
        stageRects(upload, mapped, offsets);
        SDL_UnmapGPUTransferBuffer(device_, staging);
        SDL_GPUCopyPass *pass = SDL_BeginGPUCopyPass(uploadCmd_);
        if (pass) {
            copyRects(pass, staging, texture, *upload.rects, offsets);
            SDL_EndGPUCopyPass(pass);
        }

        SDL_ReleaseGPUTransferBuffer(device_, staging);

        return pass != nullptr;
    }

    void SdlGpuGlyphAtlas::releasePageStorage(AtlasPageKind kind) {
        GpuPage &page = pages_[size_t(kind)];
        if (device_ && page.texture) {
            SDL_ReleaseGPUTexture(device_, page.texture);
            CREACT_BENCH_GAUGE(GlyphAtlases, -1, -page.bytes);
        }

        if (device_ && page.sampler) SDL_ReleaseGPUSampler(device_, page.sampler);

        page = GpuPage{};
    }
}
