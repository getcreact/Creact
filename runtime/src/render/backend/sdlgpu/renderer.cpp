#include "assets/asset_names.h"
#include "assets/asset_sources.h"
#include "core/math.h"
#include "creact/sdlgpu_texture_resolver.hpp"
#include "diagnostics/bench_probes.h"
#include "diagnostics/log.h"
#include "render/backend/draw/draw_list.h"
#include "render/backend/renderer.h"
#include "render/backend/sdlgpu/frame_recorder.h"
#include "render/backend/sdlgpu/glyph_atlas.h"
#include "render/backend/sdlgpu/surface_pipelines.h"
#include "render/backend/texture_handle_cache.h"
#include "render/generated_images.h"

#include <SDL3/SDL.h>

#include <memory>
#include <string_view>

namespace creact {
    namespace {
        constexpr uint32_t kFallbackColorFormat = SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM;

#if defined(CREACT_HAS_SDLGPU_TEXTURE_RESOLVER) && CREACT_HAS_SDLGPU_TEXTURE_RESOLVER
        using DecodedTextures = SdlGpuTextureResolver;
#else
        struct DecodedTextures {
            DecodedTextures(SDL_GPUDevice *, IAssetSource *) {}

            SDL_GPUTexture *texture(const std::string &) { return nullptr; }

            void invalidate(const std::string &) {}

            void invalidateAll() {}
        };
#endif

        uint32_t swapchainFormat(SDL_GPUDevice *device, SDL_Window *window) {
            if (!window) return kFallbackColorFormat;

            const uint32_t format = SDL_GetGPUSwapchainTextureFormat(device, window);

            return format == SDL_GPU_TEXTUREFORMAT_INVALID ? kFallbackColorFormat : format;
        }
    }

    class SDL3RendererBackend final : public IRendererBackend {
    public:
        explicit SDL3RendererBackend(RendererOptions opts)
            : opts_(std::move(opts)), assets_(opts_.assetsRoot, opts_.assetSource) {}

        ~SDL3RendererBackend() override { shutdown(); }

        bool init(std::string *error) override;

        void shutdown() override;

        void invalidateTexture(const std::string &asset) override;

        void resize(int logicalWidth, int logicalHeight, float deviceScale) override;

        void prepare(PrimitiveNode *, int, int) override {}

        bool submit(PrimitiveNode *root, const FrameTarget &target) override;

        void surfaceLost() override;

        bool surfaceRestored(void *nativeWindow, std::string *error) override;

        MeasureGlyphSource *measureGlyphs() override { return glyphs_.hasFonts() ? &glyphs_ : nullptr; }

        void setSystemFontFamilies(const SystemFontFamilies &families) override {
            glyphs_.setSystemFontFamilies(families);
        }

        bool wantsAnotherFrame() const override { return glyphs_.wantsRetryFrame(); }

    private:
        SDL_GPUDevice *device() const { return static_cast<SDL_GPUDevice *>(opts_.nativeDevice); }

        bool createSurfaceResources(std::string *error);

        void loadFonts();

        void *resolveTexture(std::string_view asset);

        Size2 viewportFor(const FrameTarget &target) const;

        RendererOptions opts_;
        AssetSourceRef assets_;
        int w_ = 0;
        int h_ = 0;
        float scale_ = 1.0f;
        bool initialized_ = false;
        SurfacePipelines pipes_;
        SdlGpuGlyphAtlas glyphs_;
        DrawList drawList_;
        TextureHandleCache<SDL_GPUTexture *> textures_;
        std::unique_ptr<DecodedTextures> decoder_;
        DrawList::TextureResolver textureResolver_;
    };

    bool SDL3RendererBackend::createSurfaceResources(std::string *error) {
        if (!device()) {
            if (error) *error = "Renderer: no GPU device";

            return false;
        }

        const uint32_t format = swapchainFormat(device(), static_cast<SDL_Window *>(opts_.nativeWindow));

        return pipes_.create(PipelineSource{device(), format, opts_.assetsRoot.c_str(), opts_.assetSource}, error);
    }

    bool SDL3RendererBackend::init(std::string *error) {
        if (!device()) {
            CREACT_LOG_ERROR("Renderer::init: no GPU device");
            if (error) *error = "Renderer::init: no GPU device";

            return false;
        }

        if (!createSurfaceResources(error)) return false;

        glyphs_.attach(device());
        loadFonts();
        if (!decoder_) decoder_ = std::make_unique<DecodedTextures>(device(), &assets_);

        textureResolver_ = [this](std::string_view asset) { return resolveTexture(asset); };
        initialized_ = true;

        return true;
    }

    void SDL3RendererBackend::loadFonts() {
        glyphs_.setSystemFontFamilies(opts_.systemFonts);
        if (glyphs_.loadFonts(assets_)) return;

        CREACT_LOG_ERROR("creact: no font could be loaded, so every glyph will be invisible.");
        CREACT_LOG_ERROR("creact: searched \"%s\" for Default-Regular.ttf / Default.ttf / *.ttf, then the system "
                         "font paths.",
                         joinAssetPath(opts_.assetsRoot, asset_names::kFontsDir).c_str());
    }

    void *SDL3RendererBackend::resolveTexture(std::string_view asset) {
        return textures_.get(asset, [this](const std::string &name) -> SDL_GPUTexture * {
            if (opts_.resolveTexture && !isGeneratedImage(name)) {
                if (void *host = opts_.resolveTexture(name)) return static_cast<SDL_GPUTexture *>(host);
            }

            return decoder_ ? decoder_->texture(name) : nullptr;
        });
    }

    void SDL3RendererBackend::invalidateTexture(const std::string &asset) {
        if (asset.empty()) {
            if (decoder_) decoder_->invalidateAll();

            textures_.clear();

            return;
        }

        if (decoder_) decoder_->invalidate(asset);

        textures_.forget(asset);
    }

    void SDL3RendererBackend::shutdown() {
        invalidateTexture({});
        pipes_.release();
        glyphs_.detach();
        initialized_ = false;
    }

    void SDL3RendererBackend::surfaceLost() {
        if (!initialized_) return;

        pipes_.release();
        if (decoder_) decoder_->invalidateAll();

        textures_.clear();
        initialized_ = false;
    }

    bool SDL3RendererBackend::surfaceRestored(void *nativeWindow, std::string *error) {
        if (initialized_) return true;

        if (nativeWindow) opts_.nativeWindow = nativeWindow;

        initialized_ = createSurfaceResources(error);

        return initialized_;
    }

    void SDL3RendererBackend::resize(int logicalWidth, int logicalHeight, float deviceScale) {
        w_ = logicalWidth;
        h_ = logicalHeight;
        scale_ = positiveOrOne(deviceScale);
    }

    Size2 SDL3RendererBackend::viewportFor(const FrameTarget &target) const {
        return Size2{
            target.width > 0 ? float(target.width) : float(w_) * scale_,
            target.height > 0 ? float(target.height) : float(h_) * scale_
        };
    }

    bool SDL3RendererBackend::submit(PrimitiveNode *root, const FrameTarget &target) {
        auto *cmd = static_cast<SDL_GPUCommandBuffer *>(target.commandBuffer);
        auto *color = static_cast<SDL_GPUTexture *>(target.colorTarget);
        if (!initialized_ || !root || !cmd || !color || w_ <= 0 || h_ <= 0) return false;

        const Size2 viewport = viewportFor(target);
        const Size2 logical{float(w_), float(h_)};
        GlyphSource *glyphSource = glyphs_.hasFonts() ? &glyphs_ : nullptr;
        drawList_.setViewport(logical.w, logical.h);
        {
            CREACT_BENCH_STAGE(Draw);
            drawList_.build(root, textureResolver_, glyphSource, viewport.w / logical.w, viewport.h / logical.h);
        }
        CREACT_BENCH_STAGE(Record);
        FrameRecorder recorder(pipes_, glyphs_, drawList_, FrameSurface{cmd, color, viewport, logical});

        return recorder.record();
    }

    std::unique_ptr<IRendererBackend> createRendererSDL3(RendererOptions opts) {
        return std::make_unique<SDL3RendererBackend>(std::move(opts));
    }
}
