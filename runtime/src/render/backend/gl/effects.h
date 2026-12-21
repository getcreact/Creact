#ifndef CREACT_RENDER_BACKEND_GL_EFFECTS_H
#define CREACT_RENDER_BACKEND_GL_EFFECTS_H

#include "render/backend/effect_uniforms.h"
#include "render/backend/gl/gl_api.h"
#include "render/backend/gl/layer_targets.h"

#include <array>
#include <optional>
#include <vector>

namespace creact {
    struct GLSurface {
        GLuint framebuffer = 0;
        GLuint texture = 0;
        EffectTarget space;
        ScissorRect valid;

        explicit operator bool() const { return framebuffer != 0 || texture != 0; }

        GLLayerTargets::Target target() const { return GLLayerTargets::Target{framebuffer, texture}; }
    };

    struct GLEffectPass {
        EffectFrame frame;
        ScissorRect scissor;
        GLSurface target;
        ClipUniforms clip;
    };

    class GLEffects {
    public:
        static constexpr int kScratchIdleFrames = int(LayerPool<GLLayerTargets::Target>::kIdleFrames);

        void compositeLayer(const GLEffectPass &pass, const GLSurface &layer, const ClipRect &bounds,
                            const LayerEffect &effect);

        void backdrop(const GLEffectPass &pass, const GLSurface &source, const ClipRect &bounds,
                      const LayerEffect &effect);

        void endFrame();

        void release();

        void forget();

    private:
        static constexpr size_t kUniformFields = 17;

        struct Area {
            ScissorRect region;
            ScissorRect draw;
        };

        static std::optional<Area> areaFor(const GLEffectPass &pass, const ClipRect &bounds);

        static Area localArea(const Area &area, const EffectTarget &space);

        bool ready(const EffectFrame &frame);

        void drawLayer(const GLEffectPass &pass, const GLSurface &layer, const Area &area, const LayerEffect &effect);

        void drawShadow(const GLEffectPass &pass, const GLSurface &layer, const Area &area, const LayerEffect &effect);

        GLuint copyBackdrop(const GLEffectPass &pass, const EffectTarget &space, const ScissorRect &draw);

        void drawBackdrop(const GLEffectPass &pass, const GLSurface &source, const Area &area,
                          const LayerEffect &effect);

        GLLayerTargets::Target hold(GLLayerTargets::Target target);

        GLLayerTargets::Target copyForBackdrop(const GLSurface &source, const ScissorRect &needed,
                                               const EffectTarget &space);

        GLuint blurInto(const EffectFrame &local, GLLayerTargets::Target source, const Area &area, float sigma);

        GLuint blurAtFullSize(const EffectFrame &local, GLuint source, const Area &area, float sigma);

        GLuint blurDownsampled(const EffectFrame &local, GLLayerTargets::Target source, const Area &area, float sigma,
                               int levels);

        void blurPasses(const EffectFrame &local, GLuint source, GLLayerTargets::Target via,
                        GLLayerTargets::Target into, const Area &area, float sigma);

        void runPass(const EffectTarget &space, GLuint framebuffer, const ScissorRect &scissor, const EffectUniforms &u,
                     GLuint src, GLuint backdrop);

        void finish(GLuint framebuffer);

        GLuint program_ = 0;
        GLuint emptyVao_ = 0;
        bool failed_ = false;
        std::array<GLint, kUniformFields> uniforms_{};
        GLLayerTargets scratch_;
        std::vector<GLLayerTargets::Target> held_;
    };
}

#endif
