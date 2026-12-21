#include "render/backend/gl/effects.h"

#include "diagnostics/log.h"
#include "render/backend/gl/blend_state.h"
#include "render/backend/gl/programs.h"
#include "render/backend/gl/shader_sources.h"

#include <cstddef>

namespace creact {
    namespace {
        struct UniformField {
            const char *name;
            size_t offset;
            GLsizei count;
        };

        constexpr UniformField kFieldTable[] = {
            {"uInfo", offsetof(EffectUniforms, info), 1},
            {"uFrame", offsetof(EffectUniforms, frame), 1},
            {"uOffset", offsetof(EffectUniforms, offset), 1},
            {"uParams", offsetof(EffectUniforms, params), 1},
            {"uBlur", offsetof(EffectUniforms, blur), 1},
            {"uClamp", offsetof(EffectUniforms, clampRect), 1},
            {"uMatrix", offsetof(EffectUniforms, matrix), 5},
            {"uMaskMatrix", offsetof(EffectUniforms, maskMatrix), 1},
            {"uMaskOffset", offsetof(EffectUniforms, maskOffset), 1},
            {"uMaskRadii", offsetof(EffectUniforms, maskRadii), 1},
            {"uPoints", offsetof(EffectUniforms, points), kMaxMaskPoints / 2},
            {"uShadowColor", offsetof(EffectUniforms, shadowColor), 1},
            {"uShadowOffset", offsetof(EffectUniforms, shadowOffset), 1},
            {"uClipInfo", offsetof(EffectUniforms, clip) + offsetof(ClipUniforms, info), 1},
            {"uClipMatrix", offsetof(EffectUniforms, clip) + offsetof(ClipUniforms, matrix), kMaxShapedClips},
            {"uClipOffset", offsetof(EffectUniforms, clip) + offsetof(ClipUniforms, offset), kMaxShapedClips},
            {"uClipRadii", offsetof(EffectUniforms, clip) + offsetof(ClipUniforms, radii), kMaxShapedClips},
        };
    }

    std::optional<GLEffects::Area> GLEffects::areaFor(const GLEffectPass &pass, const ClipRect &bounds) {
        const ScissorRect region = effectRegion(bounds, pass.frame);
        const ScissorRect draw = intersect(region, intersect(pass.scissor, pass.target.valid));
        if (draw.empty()) return std::nullopt;

        return Area{region, draw};
    }

    GLEffects::Area GLEffects::localArea(const Area &area, const EffectTarget &space) {
        return Area{localRegion(area.region, space), localRegion(area.draw, space)};
    }

    bool GLEffects::ready(const EffectFrame &frame) {
        static_assert(std::size(kFieldTable) == kUniformFields);
        if (failed_ || frame.width <= 0 || frame.height <= 0) return false;

        if (program_) return true;

        program_ = linkGlProgram(glsl::effectProgram());
        if (!program_) {
            CREACT_LOG_ERROR("creact GL: the effect program failed to build; filters, clip-path and blend modes "
                             "are skipped");
            failed_ = true;

            return false;
        }

        for (size_t i = 0; i < kUniformFields; ++i) {
            uniforms_[i] = glGetUniformLocation(program_, kFieldTable[i].name);
        }

        glUseProgram(program_);
        glUniform1i(glGetUniformLocation(program_, "uSrc"), 0);
        glUniform1i(glGetUniformLocation(program_, "uBackdrop"), 1);
        glGenVertexArrays(1, &emptyVao_);

        return true;
    }

    GLLayerTargets::Target GLEffects::hold(GLLayerTargets::Target target) {
        if (target) held_.push_back(target);

        return target;
    }

    void GLEffects::finish(GLuint framebuffer) {
        for (const GLLayerTargets::Target &target: held_) scratch_.giveBack(target);
        held_.clear();
        glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
        enableGlBlend(BlendMode::Normal);
        glActiveTexture(GL_TEXTURE0);
    }

    void GLEffects::runPass(const EffectTarget &space, GLuint framebuffer, const ScissorRect &scissor,
                            const EffectUniforms &u, GLuint src, GLuint backdrop) {
        glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
        glViewport(0, 0, space.width, space.height);
        glEnable(GL_SCISSOR_TEST);
        glScissor(scissor.x, space.height - scissor.y - scissor.h, scissor.w, scissor.h);
        glUseProgram(program_);
        const auto *bytes = reinterpret_cast<const std::byte *>(&u);
        for (size_t i = 0; i < kUniformFields; ++i) {
            const UniformField &field = kFieldTable[i];
            glUniform4fv(uniforms_[i], field.count, reinterpret_cast<const float *>(bytes + field.offset));
        }

        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, backdrop ? backdrop : src);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, src);
        glBindVertexArray(emptyVao_);
        glDrawArrays(GL_TRIANGLES, 0, 3);
    }

    void GLEffects::compositeLayer(const GLEffectPass &pass, const GLSurface &layer, const ClipRect &bounds,
                                   const LayerEffect &effect) {
        const std::optional<Area> area = areaFor(pass, bounds);
        if (area && layer.texture && ready(pass.frame)) drawLayer(pass, layer, *area, effect);

        finish(pass.target.framebuffer);
    }

    void GLEffects::drawLayer(const GLEffectPass &pass, const GLSurface &layer, const Area &area,
                              const LayerEffect &effect) {
        if (effect.shadow.present) drawShadow(pass, layer, area, effect);

        const EffectFrame &frame = pass.frame;
        const EffectTarget &src = layer.space;
        const EffectTarget &dest = pass.target.space;
        GLuint texture = layer.texture;
        if (effectBlurs(effect, frame)) {
            const GLuint blurred = blurInto(localFrame(frame, src), layer.target(), localArea(area, src), effect.blur);
            if (blurred) texture = blurred;
        }

        const GLuint backdrop = effect.readsBackdrop() ? copyBackdrop(pass, src, area.draw) : 0;
        const bool inShader = backdrop != 0;
        if (inShader) glDisable(GL_BLEND);
        else enableGlBlend(effect.fixedBlend() ? effect.blend : BlendMode::Normal);

        runPass(dest, pass.target.framebuffer, localRegion(area.draw, dest),
                compositeUniforms(frame, effect, src, dest, inShader, pass.clip), texture, backdrop);
    }

    void GLEffects::drawShadow(const GLEffectPass &pass, const GLSurface &layer, const Area &area,
                               const LayerEffect &effect) {
        const EffectFrame &frame = pass.frame;
        const EffectTarget &src = layer.space;
        const EffectTarget &dest = pass.target.space;
        GLuint texture = layer.texture;
        if (shadowBlurs(effect, frame)) {
            const Area source{area.region, shadowSource(area.draw, area.region, frame, effect.shadow)};
            if (source.draw.empty()) return;

            const GLuint blurred = blurInto(localFrame(frame, src), layer.target(), localArea(source, src),
                                            effect.shadow.sigma);
            if (blurred) texture = blurred;
        }

        enableGlBlend(effect.fixedBlend() ? effect.blend : BlendMode::Normal);
        runPass(dest, pass.target.framebuffer, localRegion(area.draw, dest),
                shadowUniforms(frame, effect, src, dest, area.region, pass.clip), texture, 0);
    }

    void GLEffects::endFrame() {
        scratch_.endFrame();
    }

    void GLEffects::release() {
        if (program_) glDeleteProgram(program_);

        if (emptyVao_) glDeleteVertexArrays(1, &emptyVao_);

        scratch_.release();
        forget();
    }

    void GLEffects::forget() {
        program_ = 0;
        emptyVao_ = 0;
        failed_ = false;
        uniforms_ = {};
        held_.clear();
        scratch_.forget();
    }
}
