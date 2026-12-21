#include "render/backend/gl/effects.h"

#include "render/backend/gl/framebuffer_blit.h"

namespace creact {
    GLuint GLEffects::blurInto(const EffectFrame &local, GLLayerTargets::Target source, const Area &area, float sigma) {
        const int levels = blurDownsampleLevels(local, sigma);
        if (levels == 0) return blurAtFullSize(local, source.texture, area, sigma);

        return blurDownsampled(local, source, area, sigma, levels);
    }

    GLuint GLEffects::blurAtFullSize(const EffectFrame &local, GLuint source, const Area &area, float sigma) {
        const GLLayerTargets::Target a = hold(scratch_.acquire(local.width, local.height));
        const GLLayerTargets::Target b = hold(scratch_.acquire(local.width, local.height));
        if (!a || !b) return 0;

        blurPasses(local, source, a, b, area, sigma);

        return b.texture;
    }

    GLuint GLEffects::blurDownsampled(const EffectFrame &local, GLLayerTargets::Target source, const Area &area,
                                      float sigma, int levels) {
        const DownsampledBlur plan = planDownsampledBlur(local, area.region, area.draw, sigma, levels);
        const GLLayerTargets::Target out = hold(scratch_.acquire(local.width, local.height));
        const GLLayerTargets::Target a = hold(scratch_.acquire(plan.reduced.width, plan.reduced.height));
        const GLLayerTargets::Target b = hold(scratch_.acquire(plan.reduced.width, plan.reduced.height));
        if (!out || !a || !b) return 0;

        glDisable(GL_SCISSOR_TEST);
        BlitSide from{source.framebuffer, local.height, plan.work};
        GLLayerTargets::Target level = a;
        for (int step = 1; step <= levels; ++step) {
            level = step % 2 == 1 ? a : b;
            const BlitSide to{level.framebuffer, plan.reduced.height, downsampledRegion(plan.work, step)};
            blitFramebuffer(from, to, GL_LINEAR);
            from = to;
        }

        const GLLayerTargets::Target other = level == a ? b : a;
        blurPasses(plan.reduced, level.texture, other, level, Area{plan.region, plan.draw}, sigma);
        glDisable(GL_SCISSOR_TEST);
        blitFramebuffer(BlitSide{level.framebuffer, plan.reduced.height, plan.visible},
                        BlitSide{out.framebuffer, local.height, upsampledRegion(plan.visible, levels)}, GL_LINEAR);

        return out.texture;
    }

    void GLEffects::blurPasses(const EffectFrame &local, GLuint source, GLLayerTargets::Target via,
                               GLLayerTargets::Target into, const Area &area, float sigma) {
        const EffectTarget space{0, 0, local.width, local.height};
        glDisable(GL_BLEND);
        runPass(space, via.framebuffer, blurRows(local, area.region, area.draw, sigma),
                blurPassUniforms(local, area.region, BlurAxis::Horizontal, sigma), source, 0);
        runPass(space, into.framebuffer, area.draw, blurPassUniforms(local, area.region, BlurAxis::Vertical, sigma),
                via.texture, 0);
    }
}
