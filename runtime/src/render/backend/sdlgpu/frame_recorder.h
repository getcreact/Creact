#ifndef CREACT_RENDER_BACKEND_SDLGPU_FRAME_RECORDER_H
#define CREACT_RENDER_BACKEND_SDLGPU_FRAME_RECORDER_H

#include "render/backend/clip_shape_stack.h"
#include "render/backend/draw/draw_list.h"
#include "render/backend/effect_uniforms.h"
#include "render/backend/layer_stack.h"
#include "render/backend/scissor_stack.h"
#include "render/backend/sdlgpu/glyph_atlas.h"
#include "render/backend/sdlgpu/surface_pipelines.h"
#include "render/backend/shadow_geometry.h"

#include <SDL3/SDL_gpu.h>

namespace creact {
    inline SDL_Rect toSdlRect(const ScissorRect &r) {
        return SDL_Rect{r.x, r.y, r.w, r.h};
    }

    inline void setFullViewport(SDL_GPURenderPass *pass, Size2 size) {
        const SDL_GPUViewport viewport{0.0f, 0.0f, size.w, size.h, 0.0f, 1.0f};
        SDL_SetGPUViewport(pass, &viewport);
    }

    struct FrameSurface {
        SDL_GPUCommandBuffer *cmd = nullptr;
        SDL_GPUTexture *target = nullptr;
        Size2 viewport;
        Size2 logical;
    };

    struct SdlSurface {
        SDL_GPUTexture *texture = nullptr;
        LayerRect rect;

        explicit operator bool() const { return texture != nullptr; }

        EffectTarget effectTarget() const { return EffectTarget{rect.x, rect.y, rect.targetW, rect.targetH}; }

        ScissorRect valid() const { return ScissorRect{rect.x, rect.y, rect.w, rect.h}; }
    };

    class FrameRecorder {
    public:
        FrameRecorder(SurfacePipelines &pipes, SdlGpuGlyphAtlas &glyphs, const DrawList &list,
                      const FrameSurface &surface);

        bool record();

    private:
        bool recordCommands();

        struct Globals {
            float viewport[2];
            float origin[2];
        };

        struct ShadowBatch {
            DrawKind kind;
            size_t first;
            size_t end;
            float blurPx;
            SDL_GPUTexture *texture;

            bool hasSilhouettes() const { return kind == DrawKind::TextShadow || texture; }
        };

        struct BlurArea {
            ScissorRect region;
            ScissorRect draw;
        };

        void prepareShadows();

        void uploadInstances();

        SDL_GPURenderPass *openPass(const SdlSurface &surface, SDL_GPULoadOp load);

        SDL_GPURenderPass *beginCurrentPass(SDL_GPULoadOp load = SDL_GPU_LOADOP_LOAD);

        void reopenPass();

        void pushGlobals(const SdlSurface &surface);

        void pushClipUniforms(const ClipUniforms &uniforms);

        void beginLayer(const DrawCmd &cmd);

        void endLayer(const DrawCmd &cmd);

        bool endLayerWithEffect(const DrawCmd &cmd, const SdlSurface &layer, const ClipRect &bounds);

        void drawLayerShadow(const LayerEffect &effect, const SdlSurface &layer, const ScissorRect &region,
                             const ScissorRect &draw);

        SDL_GPUTexture *copyParentBackdrop(const SdlSurface &parent, const EffectTarget &src, const ScissorRect &draw);

        void drawBackdrop(const DrawCmd &cmd);

        void drawBoxes(const DrawCmd &cmd);

        EffectFrame effectFrame() const;

        SDL_GPUTexture *blurTexture(const EffectFrame &local, SDL_GPUTexture *source, const BlurArea &area,
                                    float sigma);

        SDL_GPUTexture *blurAtFullSize(const EffectFrame &local, SDL_GPUTexture *source, const BlurArea &area,
                                       float sigma);

        SDL_GPUTexture *blurDownsampled(const EffectFrame &local, SDL_GPUTexture *source, const BlurArea &area,
                                        float sigma, int levels);

        SDL_GPUTexture *downsample(SDL_GPUTexture *source, const DownsampledBlur &plan, SDL_GPUTexture *a,
                                   SDL_GPUTexture *b, int levels);

        bool blurPasses(const EffectFrame &local, SDL_GPUTexture *source, SDL_GPUTexture *via, SDL_GPUTexture *into,
                        const BlurArea &area, float sigma);

        void blit(SDL_GPUTexture *from, const ScissorRect &fromRect, SDL_GPUTexture *to, const ScissorRect &toRect);

        bool copyRegion(SDL_GPUTexture *src, const ScissorRect &from, SDL_GPUTexture *dst, const ScissorRect &to);

        SDL_GPUTexture *clearedTarget(int width, int height);

        SDL_GPUTexture *copyForBackdrop(const SdlSurface &source, const ScissorRect &needed, const EffectTarget &space);

        void compositeEffect(const ScissorRect &draw, const EffectUniforms &u, SDL_GPUTexture *src,
                             SDL_GPUTexture *backdrop, bool opaque, BlendMode fixedBlend);

        SDL_GPURenderPass *beginTargetPass(SDL_GPUTexture *target, Size2 size, const ScissorRect &scissor);

        void setScissor(SDL_GPURenderPass *pass, const ScissorRect &local);

        ScissorRect visibleScissor() const;

        void applyScissor();

        void applyClip();

        size_t drawCommand(size_t index);

        void drawText(const DrawCmd &cmd);

        void drawImage(const DrawCmd &cmd);

        ShadowBatch shadowBatchAt(size_t index) const;

        size_t drawShadowBatch(size_t index);

        bool shadowBounds(const ShadowBatch &batch, BlurBox &box) const;

        bool renderShadowSilhouettes(const ShadowBatch &batch, const ScissorRect &scissor);

        SDL_GPUTexture *blurSilhouettes(float blurPx, BlurBox &box);

        void compositeShadow(SDL_GPUTexture *blurred, const BlurBox &box);

        void endPass();

        Size2 targetSize() const;

        SurfacePipelines &pipes_;
        SdlGpuGlyphAtlas &glyphs_;
        const DrawList &list_;
        FrameSurface surface_;
        SdlSurface root_;
        ScissorStack scissors_;
        ClipShapeStack clips_;
        LayerStack<SdlSurface> layers_;
        SDL_GPURenderPass *pass_ = nullptr;
        float dpiScale_ = 1.0f;
        bool textShadows_ = false;
        bool imageShadows_ = false;
        bool blurReady_ = false;
    };
}

#endif
