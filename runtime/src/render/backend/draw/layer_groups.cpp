#include "render/backend/draw/layer_groups.h"

#include "diagnostics/log.h"
#include "render/backend/draw/layer_bounds.h"
#include "render/backend/draw/layer_flatten.h"

#include <algorithm>
#include <cmath>
#include <utility>
#include <vector>

namespace creact {
    namespace {
        using Group = LayerGroups::Group;

        void warnLayerDepth() {
            diag::warnOnce("paint-layer-depth",
                           "creact: more than %zu nested opacity, filter, clip-path or blend "
                           "layers; deeper ones are drawn without their own layer",
                           LayerGroups::kMaxNestedLayers);
        }

        bool readsScreen(const LayerEffect &effect) {
            return effect.readsBackdrop() && !effect.overLayer;
        }

        void discardGroup(DrawBuffers &buffers, const Group &g) {
            buffers.mutableCommands().resize(g.cmd);
            buffers.mutableBoxes().resize(g.boxes);
            buffers.mutableTexts().resize(g.texts);
            buffers.mutableImages().resize(g.images);
        }

        bool readsBackdrop(const DrawBuffers &buffers) {
            const std::vector<LayerEffect> &effects = buffers.effects();

            return std::any_of(buffers.commands().begin(), buffers.commands().end(), [&](const DrawCmd &c) {
                return c.kind == DrawKind::Backdrop ||
                       (c.kind == DrawKind::EndLayer && c.effect >= 0 && readsScreen(effects[size_t(c.effect)]));
            });
        }
    }

    void LayerGroups::beginFrame() {
        count_ = 0;
        open_ = 0;
        escapedClipDepth_ = kNoEscape;
        firstCommand_ = 0;
        rootReserved_ = false;
    }

    bool LayerGroups::depthLeft() const {
        if (open_ < kMaxNestedLayers) return true;

        warnLayerDepth();

        return false;
    }

    LayerGroups::Group LayerGroups::begin(DrawBuffers &buffers) {
        ++open_;
        Group g;
        g.layered = true;
        g.cmd = buffers.beginLayer();
        g.boxes = buffers.boxes().size();
        g.texts = buffers.texts().size();
        g.images = buffers.images().size();
        g.enclosingEscape = std::exchange(escapedClipDepth_, kNoEscape);

        return g;
    }

    void LayerGroups::end(DrawTarget target, const Group &g, float opacity, const LayerEffect *effect) {
        --open_;
        const size_t escaped = escapedClipDepth_;
        escapedClipDepth_ = std::min(g.enclosingEscape, escaped);
        if (flattenable(target.buffers, g)) {
            multiplyGroup(target.buffers, g, opacity);
            target.buffers.dropLayer(g.cmd);

            return;
        }

        const std::optional<AffineBounds> bounds = groupBounds(target.buffers, g, effect);
        const DrawBuffers::SuspendedClips clips = target.buffers.suspendClips(escaped);
        const bool kept = close(target, g, bounds, opacity, effect);
        target.buffers.resumeClips(clips);
        if (!kept) discardGroup(target.buffers, g);
    }

    bool LayerGroups::close(DrawTarget target, const Group &g, const std::optional<AffineBounds> &bounds, float opacity,
                            const LayerEffect *effect) {
        const std::optional<ClipRect> rect = bounds ? pixelRect(target, grownBounds(*bounds, 1.0f)) : std::nullopt;
        if (!rect) return false;

        const int effectIndex = effect ? target.buffers.addEffect(*effect) : -1;
        DrawBuffers &buffers = target.buffers;
        buffers.endLayer(g.cmd, *rect, layerRectFor(*rect, buffers.layerSpace()), opacity,
                         target.surface.features.layerFlipV, effectIndex);
        ++count_;

        return true;
    }

    void LayerGroups::noteClipEscape(size_t frameClipDepth, size_t clipDepth) {
        if (frameClipDepth < clipDepth) escapedClipDepth_ = std::min(escapedClipDepth_, frameClipDepth);
    }

    void LayerGroups::reserveRootLayer(DrawTarget target) {
        rootReserved_ = target.surface.canApplyEffects();
        if (rootReserved_) target.buffers.beginLayer();
    }

    void LayerGroups::wrapInRootLayer(DrawTarget target) {
        if (!rootReserved_) return;

        if (!readsBackdrop(target.buffers)) {
            firstCommand_ = 1;

            return;
        }

        const DrawSurface &surface = target.surface;
        DrawBuffers &buffers = target.buffers;
        buffers.endLayer(0, ClipRect{0.0f, 0.0f, surface.width, surface.height}, fullLayerRect(buffers.layerSpace()),
                         1.0f, surface.features.layerFlipV);
        ++count_;
    }

    std::optional<ClipRect> pixelRect(DrawTarget target, const AffineBounds &b) {
        AffineBounds clip{0.0f, 0.0f, target.surface.width, target.surface.height};
        if (const ClipRect *s = target.buffers.clipBounds()) {
            clip = intersect(clip, AffineBounds{s->x, s->y, s->x + s->w, s->y + s->h});
        }

        const AffineBounds r = intersect(
            AffineBounds{std::floor(b.x0), std::floor(b.y0), std::ceil(b.x1), std::ceil(b.y1)}, clip);
        if (r.empty()) return std::nullopt;

        return ClipRect{r.x0, r.y0, r.x1 - r.x0, r.y1 - r.y0};
    }
}
