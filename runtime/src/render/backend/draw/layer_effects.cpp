#include "render/backend/draw/layer_effects.h"

#include "diagnostics/log.h"
#include "render/backend/draw/box_emitter.h"
#include "render/backend/draw/effect_masks.h"
#include "render/backend/draw/opacity.h"
#include "render/backend/draw/shadow_blur.h"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <optional>

namespace creact {
    namespace {
        bool isImageType(PrimitiveType t) {
            return t == PrimitiveType::Image || t == PrimitiveType::Sprite || t == PrimitiveType::NineSlice ||
                   t == PrimitiveType::Svg;
        }

        bool drawsOnlyItsImage(const PrimitiveNode &n) {
            return isImageType(n.type) && n.children.empty() && !paintsBox(n);
        }

        bool hasDropShadow(const PrimitiveNode &n) {
            return n.paint.hasDecor() && n.paint.decor().filterDropShadow.present;
        }

        bool dropShadowFollowsOwnShape(const PrimitiveNode &n) {
            if (n.type == PrimitiveType::TextInput) return true;

            if (!n.children.empty()) return false;

            return n.type == PrimitiveType::Box || (drawsOnlyItsImage(n) && n.type != PrimitiveType::NineSlice);
        }

        bool shadowsWhatItPaints(const PrimitiveNode &n) {
            return hasDropShadow(n) && !dropShadowFollowsOwnShape(n);
        }

        LayerShadow layerShadow(const DecorPaint &decor, const FilterSpec &filter, const Affine2D &world,
                                float opacity) {
            const ShadowSpec &sh = decor.filterDropShadow;
            LayerShadow s;
            s.present = true;
            s.filtered = decor.filtersDropShadow;
            s.dx = world.a * sh.offsetX + world.c * sh.offsetY;
            s.dy = world.b * sh.offsetX + world.d * sh.offsetY;
            const float shadowSigma = 0.5f * clampShadowBlur(sh.blur, kMaxShadowBlur) *
                                      std::sqrt(std::fabs(world.determinant()));
            s.sigma = std::hypot(shadowSigma, filter.blur);
            const Color c = premultipliedShadow(sh, opacity);
            s.color[0] = c.r;
            s.color[1] = c.g;
            s.color[2] = c.b;
            s.color[3] = c.a;

            return s;
        }

        void warnEffectsUnsupported() {
            diag::warnOnce("paint-effects-backend",
                           "creact: this backend has no offscreen layers; filter, "
                           "backdrop-filter, clip-path and blend modes other than screen/multiply/plus-lighter on "
                           "images are skipped");
        }

        LayerEffect filterEffect(const FilterSpec &f) {
            LayerEffect effect;
            effect.blur = f.blur;
            effect.colorMatrix = f.hasMatrix;
            std::copy(std::begin(f.matrix), std::end(f.matrix), std::begin(effect.matrix));

            return effect;
        }

        NodeEffects dropShadowEffects(const PrimitiveNode &n, const DrawSurface &surface, const LayerGroups &groups) {
            NodeEffects fx;
            fx.dropShadow = shadowsWhatItPaints(n) && surface.canApplyEffects() && groups.depthLeft();
            fx.overLayer = groups.overLayer();

            return fx;
        }

        bool hasLayerEffects(const PrimitiveNode &n) {
            return n.paint.hasFilters() || n.paint.blendMode != BlendMode::Normal || n.paint.fx.isolate;
        }
    }

    NodeEffects nodeEffects(const PrimitiveNode &n, const DrawSurface &surface, const LayerGroups &groups) {
        if (!hasLayerEffects(n)) return dropShadowEffects(n, surface, groups);

        NodeEffects fx;
        const FilterEffects &p = n.paint.filters();
        fx.filter = p.effectiveFilter();
        fx.dropShadow = shadowsWhatItPaints(n) || (hasDropShadow(n) && fx.filter.active());
        fx.clipPath = p.clipPath.kind != ClipPathKind::None;
        fx.isolate = n.paint.fx.isolate;
        fx.backdrop = p.backdrop.active() && surface.features.effects && surface.features.layers;
        if (p.backdrop.active() && !fx.backdrop) warnEffectsUnsupported();

        const BlendMode blend = n.paint.blendMode;
        fx.overLayer = groups.overLayer();
        const bool imageFastPath = drawsOnlyItsImage(n) && fixedFunctionBlendOver(blend, fx.overLayer) &&
                                   !fx.filter.active() && !fx.clipPath && clampedOpacity(n.paint) >= 1.0f;
        fx.blend = imageFastPath ? BlendMode::Normal : blend;
        if (!fx.needsLayer()) return fx;

        if (!surface.canApplyEffects()) {
            warnEffectsUnsupported();

            return NodeEffects{};
        }

        return groups.depthLeft() ? fx : NodeEffects{};
    }

    LayerEffect groupEffect(const PrimitiveNode &n, const NodeEffects &fx, float opacity,
                            const EffectPlacement &placement, const Affine2D &drawTransform) {
        LayerEffect effect = filterEffect(fx.filter);
        effect.opacity = opacity;
        effect.blend = fx.blend;
        effect.overLayer = fx.overLayer;
        if (fx.dropShadow) effect.shadow = layerShadow(n.paint.decor(), fx.filter, placement.world, placement.opacity);

        if (fx.clipPath) effect.mask = clipPathMask(n, drawTransform, placement.left, placement.top);

        return effect;
    }

    void emitBackdrop(const PrimitiveNode &n, const EffectPlacement &placement, bool fromParent, DrawTarget target) {
        const Affine2D &drawTransform = target.buffers.transform();
        const std::optional<ClipRect> rect = pixelRect(
            target, transformedBounds(drawTransform, placement.left, placement.top, n.layout.w, n.layout.h));
        if (!rect) return;

        LayerEffect effect = filterEffect(n.paint.filters().backdrop);
        effect.mask = boxMask(n, drawTransform, placement.left, placement.top);
        effect.fromParent = fromParent;
        effect.opacity = placement.opacity;
        target.buffers.addBackdrop(*rect, target.buffers.addEffect(effect));
    }
}
