#ifndef CREACT_RENDER_BACKEND_GL_RENDERER_H
#define CREACT_RENDER_BACKEND_GL_RENDERER_H

#include "assets/asset_sources.h"
#include "creact/gl_texture_resolver.hpp"
#include "render/backend/clip_shape_stack.h"
#include "render/backend/draw/draw_list.h"
#include "render/backend/gl/effects.h"
#include "render/backend/gl/gl_api.h"
#include "render/backend/gl/glyph_atlas.h"
#include "render/backend/gl/instance_streams.h"
#include "render/backend/gl/layer_targets.h"
#include "render/backend/gl/programs.h"
#include "render/backend/layer_stack.h"
#include "render/backend/renderer.h"
#include "render/backend/scissor_stack.h"
#include "render/backend/texture_handle_cache.h"
#include "render/backend/texture_tokens.h"

#include <memory>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

namespace creact {
    class GLRendererBackend final : public IRendererBackend {
    public:
        explicit GLRendererBackend(RendererOptions opts)
            : opts_(std::move(opts)), assets_(opts_.assetsRoot, opts_.assetSource) {
            drawList_.setFeatures(DrawFeatures{.layerFlipV = true});
        }

        ~GLRendererBackend() override { shutdown(); }

        bool init(std::string *error) override;

        void shutdown() override;

        void invalidateTexture(const std::string &asset) override;

        void resize(int logicalWidth, int logicalHeight, float deviceScale) override;

        void prepare(PrimitiveNode *root, int framebufferW, int framebufferH) override;

        bool submit(PrimitiveNode *root, const FrameTarget &target) override;

        void surfaceLost() override;

        bool surfaceRestored(void *nativeWindow, std::string *error) override;

        MeasureGlyphSource *measureGlyphs() override { return glyphs_.hasFonts() ? &glyphs_ : nullptr; }

        void setSystemFontFamilies(const SystemFontFamilies &families) override {
            glyphs_.setSystemFontFamilies(families);
        }

        bool wantsAnotherFrame() const override { return glyphs_.wantsRetryFrame(); }

    private:
        struct Framebuffer {
            int w = 0;
            int h = 0;
        };

        struct Frame {
            Framebuffer framebuffer;
            ScissorScale scale;
            ScissorStack scissors;
            ClipShapeStack clips;
            LayerStack<GLSurface> layers;
            EffectFrame effects;
            BlendMode blend = BlendMode::Normal;

            void applyScissor() const;

            void bindCurrent() const;

            GLViewport viewport() const;

            GLEffectPass effectPass() const;
        };

        Framebuffer framebufferFor(int w, int h) const;

        bool ensureGpu();

        void releaseGpu();

        bool render(Framebuffer framebuffer);

        void drawCommands(Framebuffer framebuffer);

        void drawCommand(Frame &frame, const DrawCmd &cmd);

        GLSurface layerSurface(const DrawCmd &cmd);

        void beginLayer(Frame &frame, const DrawCmd &cmd);

        void endLayer(Frame &frame, const DrawCmd &cmd);

        void drawBackdrop(Frame &frame, const DrawCmd &cmd);

        void resumeAfterEffect(Frame &frame);

        GLuint resolveTexture(void *token);

        RendererOptions opts_;
        AssetSourceRef assets_;
        int w_ = 0;
        int h_ = 0;
        float scale_ = 1.0f;
        GLPrograms programs_;
        GLInstanceStreams streams_;
        GLLayerTargets layers_;
        GLEffects effects_;
        GLGlyphAtlas glyphs_;
        DrawList drawList_;
        std::vector<TextInstance> texts_;
        TextureTokens tokens_;
        TextureHandleCache<GLuint> textures_;
#if defined(CREACT_HAS_GL_TEXTURE_RESOLVER) && CREACT_HAS_GL_TEXTURE_RESOLVER
        std::unique_ptr<GlTextureResolver> decoder_;
#endif
        std::mutex drawMutex_;
        ScissorScale preparedScale_;
        bool prepared_ = false;
        bool gpuReady_ = false;
        bool gpuFailed_ = false;
        bool surfaceGone_ = false;
    };
}

#endif
