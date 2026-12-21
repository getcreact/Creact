#include "render/backend/effect_uniforms.h"

#include <algorithm>

namespace creact {
    namespace {
        void setFrame(EffectUniforms &u, const EffectFrame &frame) {
            u.frame[0] = 1.0f / float(std::max(frame.width, 1));
            u.frame[1] = 1.0f / float(std::max(frame.height, 1));
            u.frame[2] = float(frame.height);
            u.frame[3] = frame.bottomUp ? 1.0f : 0.0f;
        }

        void setSpaces(EffectUniforms &u, const EffectFrame &frame, const EffectTarget &source,
                       const EffectTarget &dest) {
            u.frame[0] = 1.0f / float(std::max(source.width, 1));
            u.frame[1] = 1.0f / float(std::max(source.height, 1));
            u.frame[2] = float(dest.height);
            u.frame[3] = frame.bottomUp ? 1.0f : 0.0f;
            u.offset[0] = float(dest.x - source.x);
            u.offset[1] = frame.bottomUp ? float((source.y + source.height) - (dest.y + dest.height))
                                         : float(dest.y - source.y);
            u.offset[2] = float(dest.x);
            u.offset[3] = float(dest.y);
        }

        void setBlurKernel(EffectUniforms &u, const EffectFrame &frame, BlurAxis axis, float sigma) {
            const bool horizontal = axis == BlurAxis::Horizontal;
            const BlurKernel kernel = blurKernel(sigma * (horizontal ? frame.scaleX : frame.scaleY));
            u.blur[0] = horizontal ? kernel.step * u.frame[0] : 0.0f;
            u.blur[1] = horizontal ? 0.0f : kernel.step * u.frame[1];
            u.blur[2] = 1.0f / (2.0f * kernel.sigmaInSteps * kernel.sigmaInSteps);
            u.blur[3] = float(kernel.taps);
        }

        void setSampleClamp(EffectUniforms &u, const EffectFrame &frame, const ScissorRect &region) {
            const float w = float(std::max(frame.width, 1));
            const float h = float(std::max(frame.height, 1));
            const float top = frame.bottomUp ? float(frame.height - region.y - region.h) : float(region.y);
            u.clampRect[0] = (float(region.x) + 0.5f) / w;
            u.clampRect[1] = (top + 0.5f) / h;
            u.clampRect[2] = std::max(u.clampRect[0], (float(region.x + region.w) - 0.5f) / w);
            u.clampRect[3] = std::max(u.clampRect[1], (top + float(region.h) - 0.5f) / h);
        }

        void setColorMatrix(EffectUniforms &u, const LayerEffect &effect) {
            u.params[3] = effect.colorMatrix ? 1.0f : 0.0f;
            for (int row = 0; row < 4; ++row) {
                for (int col = 0; col < 4; ++col) u.matrix[row][col] = effect.matrix[row * 5 + col];
                u.matrix[4][row] = effect.matrix[row * 5 + 4];
            }
        }

        void setMask(EffectUniforms &u, const EffectMask &mask) {
            const int points = std::clamp(mask.pointCount, 0, kMaxMaskPoints);
            u.info[2] = float(static_cast<int>(mask.kind));
            u.info[3] = float(points);
            std::copy_n(mask.toLocal, 4, u.maskMatrix);
            std::copy_n(mask.toLocal + 4, 2, u.maskOffset);
            std::copy_n(mask.half, 2, u.maskOffset + 2);
            std::copy_n(mask.radii, 4, u.maskRadii);
            std::copy_n(&mask.points[0][0], 2 * points, &u.points[0][0]);
        }
    }

    EffectUniforms blurPassUniforms(const EffectFrame &frame, const ScissorRect &region, BlurAxis axis, float sigma) {
        EffectUniforms u;
        setFrame(u, frame);
        u.info[0] = kEffectModeBlur;
        setBlurKernel(u, frame, axis, sigma);
        setSampleClamp(u, frame, region);

        return u;
    }

    EffectUniforms compositeUniforms(const EffectFrame &frame, const LayerEffect &effect, const EffectTarget &source,
                                     const EffectTarget &dest, bool blendInShader, const ClipUniforms &clip) {
        EffectUniforms u;
        setSpaces(u, frame, source, dest);
        u.info[0] = kEffectModeComposite;
        u.info[1] = blendInShader ? float(static_cast<int>(effect.blend)) : 0.0f;
        u.params[0] = 1.0f / (frame.scaleX > 0.0f ? frame.scaleX : 1.0f);
        u.params[1] = 1.0f / (frame.scaleY > 0.0f ? frame.scaleY : 1.0f);
        u.params[2] = std::clamp(effect.opacity, 0.0f, 1.0f);
        setColorMatrix(u, effect);
        setMask(u, effect.mask);
        u.clip = clip;

        return u;
    }

    EffectUniforms shadowUniforms(const EffectFrame &frame, const LayerEffect &effect, const EffectTarget &source,
                                  const EffectTarget &dest, const ScissorRect &region, const ClipUniforms &clip) {
        EffectUniforms u = compositeUniforms(frame, effect, source, dest, false, clip);
        u.info[0] = kEffectModeShadow;
        setSampleClamp(u, localFrame(frame, source), localRegion(region, source));
        std::copy_n(effect.shadow.color, 4, u.shadowColor);
        const float down = frame.bottomUp ? -1.0f : 1.0f;
        u.shadowOffset[0] = effect.shadow.dx * frame.scaleX * u.frame[0];
        u.shadowOffset[1] = down * effect.shadow.dy * frame.scaleY * u.frame[1];
        u.shadowOffset[2] = effect.shadow.filtered ? 1.0f : 0.0f;

        return u;
    }
}
