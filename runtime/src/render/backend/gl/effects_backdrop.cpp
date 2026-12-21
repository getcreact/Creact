#include "render/backend/gl/effects.h"

#include "render/backend/gl/blend_state.h"
#include "render/backend/gl/framebuffer_blit.h"

namespace creact {
    GLuint GLEffects::copyBackdrop(const GLEffectPass &pass, const EffectTarget &space, const ScissorRect &draw) {
        const GLLayerTargets::Target copy = hold(scratch_.acquire(space.width, space.height));
        if (!copy) return 0;

        const EffectTarget &dest = pass.target.space;
        glDisable(GL_SCISSOR_TEST);
        blitFramebuffer(BlitSide{pass.target.framebuffer, dest.height, localRegion(draw, dest)},
                        BlitSide{copy.framebuffer, space.height, localRegion(draw, space)}, GL_NEAREST);

        return copy.texture;
    }

    void GLEffects::backdrop(const GLEffectPass &pass, const GLSurface &source, const ClipRect &bounds,
                             const LayerEffect &effect) {
        const std::optional<Area> area = areaFor(pass, bounds);
        if (area && ready(pass.frame)) drawBackdrop(pass, source, *area, effect);

        finish(pass.target.framebuffer);
    }

    GLLayerTargets::Target GLEffects::copyForBackdrop(const GLSurface &source, const ScissorRect &needed,
                                                      const EffectTarget &space) {
        const GLLayerTargets::Target copy = hold(scratch_.cleared(space.width, space.height));
        if (!copy) return copy;

        const ScissorRect visible = intersect(needed, source.valid);
        glDisable(GL_SCISSOR_TEST);
        blitFramebuffer(BlitSide{source.framebuffer, source.space.height, localRegion(visible, source.space)},
                        BlitSide{copy.framebuffer, space.height, localRegion(visible, space)}, GL_NEAREST);

        return copy;
    }

    void GLEffects::drawBackdrop(const GLEffectPass &pass, const GLSurface &source, const Area &area,
                                 const LayerEffect &effect) {
        const EffectFrame &frame = pass.frame;
        const bool blurs = effectBlurs(effect, frame);
        const ScissorRect needed = blurs ? blurReachable(frame, area.region, area.draw, effect.blur) : area.draw;
        const bool inPlace = source.texture && contains(source.valid, needed) &&
                             (blurs || source.framebuffer != pass.target.framebuffer);
        const EffectTarget space = inPlace ? source.space : backdropSpace(area.region, frame);
        const GLLayerTargets::Target input = inPlace ? source.target() : copyForBackdrop(source, needed, space);

        GLuint texture = input.texture;
        if (input && blurs) texture = blurInto(localFrame(frame, space), input, localArea(area, space), effect.blur);

        if (!input || !texture) return;

        const EffectTarget &dest = pass.target.space;
        enableGlBlend(BlendMode::Normal);
        runPass(dest, pass.target.framebuffer, localRegion(area.draw, dest),
                compositeUniforms(frame, effect, space, dest, false, pass.clip), texture, 0);
    }
}
