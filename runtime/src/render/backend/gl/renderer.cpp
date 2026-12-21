#include "render/backend/gl/renderer.h"

#include "assets/asset_names.h"
#include "core/math.h"
#include "diagnostics/log.h"
#include "render/generated_images.h"

namespace creact {
    bool GLRendererBackend::init(std::string *error) {
        glyphs_.setSystemFontFamilies(opts_.systemFonts);
        if (!glyphs_.loadFonts(assets_)) {
            const std::string dir = joinAssetPath(opts_.assetsRoot, asset_names::kFontsDir);
            CREACT_LOG_ERROR("creact: the OpenGL backend loaded no font. Every glyph would be invisible, so "
                             "startup fails.");
            CREACT_LOG_ERROR("creact: searched \"%s\" for Default-Regular.ttf / Default.ttf / *.ttf / *.otf, then "
                             "the system font paths.",
                             dir.c_str());
            if (error) *error = "OpenGL font loading failed, no font found in \"" + dir + "\"";

            return false;
        }

        return true;
    }

    void GLRendererBackend::shutdown() {
        invalidateTexture({});
        std::lock_guard<std::mutex> lock(drawMutex_);
        glyphs_.unloadFonts();
        releaseGpu();
    }

    void GLRendererBackend::releaseGpu() {
        programs_.release();
        streams_.release();
        layers_.release();
        effects_.release();
        prepared_ = false;
        gpuReady_ = false;
        gpuFailed_ = false;
    }

    bool GLRendererBackend::ensureGpu() {
        if (gpuReady_) return true;

        if (gpuFailed_) return false;

        if (!programs_.build()) {
            CREACT_LOG_ERROR("creact GL init failed: OpenGL shader creation failed");
            gpuFailed_ = true;

            return false;
        }

        if (!streams_.create()) {
            CREACT_LOG_ERROR("creact GL init failed: OpenGL buffer creation failed");
            gpuFailed_ = true;

            return false;
        }

        gpuReady_ = true;

        return true;
    }

    void GLRendererBackend::surfaceLost() {
        std::lock_guard<std::mutex> lock(drawMutex_);
        glyphs_.forgetTextures();
#if defined(CREACT_HAS_GL_TEXTURE_RESOLVER) && CREACT_HAS_GL_TEXTURE_RESOLVER
        if (decoder_) decoder_->forgetAll();
#endif
        textures_.clear();
        programs_ = GLPrograms{};
        streams_ = GLInstanceStreams{};
        layers_.forget();
        effects_.forget();
        prepared_ = false;
        gpuReady_ = false;
        gpuFailed_ = false;
        surfaceGone_ = true;
    }

    bool GLRendererBackend::surfaceRestored(void *, std::string *error) {
        std::lock_guard<std::mutex> lock(drawMutex_);

        if (!ensureGpu()) {
            if (error) *error = "OpenGL surfaceRestored: GPU resources could not be recreated";

            return false;
        }

        glyphs_.flush();
        if (!glyphs_.alphaTexture()) {
            if (error) *error = "OpenGL surfaceRestored: glyph atlas could not be re-uploaded";

            return false;
        }

        surfaceGone_ = false;

        return true;
    }

    void GLRendererBackend::resize(int logicalWidth, int logicalHeight, float deviceScale) {
        w_ = logicalWidth;
        h_ = logicalHeight;
        scale_ = positiveOrOne(deviceScale);
    }

    GLRendererBackend::Framebuffer GLRendererBackend::framebufferFor(int w, int h) const {
        return Framebuffer{requestedOrScaled(w, w_, scale_), requestedOrScaled(h, h_, scale_)};
    }

    void GLRendererBackend::prepare(PrimitiveNode *root, int framebufferW, int framebufferH) {
        if (!root || w_ <= 0 || h_ <= 0) return;

        const Framebuffer fb = framebufferFor(framebufferW, framebufferH);
        const ScissorScale scale{float(fb.w) / float(w_), float(fb.h) / float(h_)};
        std::lock_guard<std::mutex> lock(drawMutex_);
        drawList_.setViewport(float(w_), float(h_));
        drawList_.build(
            root, [this](std::string_view asset) { return tokens_.tokenFor(asset); }, &glyphs_, scale.x, scale.y);
        preparedScale_ = scale;
        prepared_ = true;
    }

    bool GLRendererBackend::submit(PrimitiveNode *, const FrameTarget &target) {
        if (target.commandBuffer || target.colorTarget) return false;

        return render(framebufferFor(target.width, target.height));
    }

    GLuint GLRendererBackend::resolveTexture(void *token) {
        const std::string *asset = tokens_.assetFor(token);
        if (!asset) return 0;

        return textures_.get(*asset, [this](const std::string &name) -> GLuint {
            if (opts_.resolveGLTexture && !isGeneratedImage(name)) {
                if (const uintptr_t host = opts_.resolveGLTexture(name)) return GLuint(host);
            }

#if defined(CREACT_HAS_GL_TEXTURE_RESOLVER) && CREACT_HAS_GL_TEXTURE_RESOLVER
            if (!decoder_) decoder_ = std::make_unique<GlTextureResolver>(&assets_);

            return decoder_->texture(name);
#else
            return 0;
#endif
        });
    }

    void GLRendererBackend::invalidateTexture(const std::string &asset) {
        std::lock_guard<std::mutex> lock(drawMutex_);
#if defined(CREACT_HAS_GL_TEXTURE_RESOLVER) && CREACT_HAS_GL_TEXTURE_RESOLVER
        if (decoder_) {
            if (asset.empty()) decoder_->invalidateAll();
            else decoder_->invalidate(asset);
        }
#endif
        if (asset.empty()) textures_.clear();
        else textures_.forget(asset);
    }

    std::unique_ptr<IRendererBackend> createRendererGL(RendererOptions opts) {
        return std::make_unique<GLRendererBackend>(std::move(opts));
    }
}
