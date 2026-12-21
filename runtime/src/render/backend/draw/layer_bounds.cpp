#include "render/backend/draw/layer_bounds.h"

#include "render/backend/draw/instance_bounds.h"

#include <algorithm>
#include <vector>

namespace creact {
    namespace {
        using Group = LayerGroups::Group;

        AffineBounds withShadow(const AffineBounds &b, const LayerShadow &s) {
            if (!s.present) return b;

            const float reach = 3.0f * s.sigma;

            return unite(
                b, AffineBounds{b.x0 + s.dx - reach, b.y0 + s.dy - reach, b.x1 + s.dx + reach, b.y1 + s.dy + reach});
        }

        void uniteInto(std::optional<AffineBounds> &acc, const AffineBounds &b) {
            acc = acc ? unite(*acc, b) : b;
        }

        template<typename Instance>
        void uniteInstances(std::optional<AffineBounds> &acc, const std::vector<Instance> &list, size_t from) {
            for (size_t i = from; i < list.size(); ++i) uniteInto(acc, instanceScreenBounds(list[i]));
        }

        void uniteBackdrops(std::optional<AffineBounds> &acc, const std::vector<DrawCmd> &cmds, size_t fromCmd) {
            for (size_t c = fromCmd; c < cmds.size(); ++c) {
                if (cmds[c].kind != DrawKind::Backdrop) continue;

                const ClipRect &r = cmds[c].clip;
                uniteInto(acc, AffineBounds{r.x, r.y, r.x + r.w, r.y + r.h});
            }
        }

        template<typename Instance>
        AffineBounds haloBounds(const Instance &inst, float halo) {
            return transformedBounds(instanceTransform(inst), inst.x - halo, inst.y - halo, inst.w + 2.0f * halo,
                                     inst.h + 2.0f * halo);
        }

        template<typename Instance>
        void uniteShadowHalos(std::optional<AffineBounds> &acc, const std::vector<DrawCmd> &cmds, size_t fromCmd,
                              DrawKind kind, const std::vector<Instance> &list) {
            for (size_t c = fromCmd; c < cmds.size(); ++c) {
                if (cmds[c].kind != kind) continue;

                const float halo = 1.5f * std::max(cmds[c].shadowBlur, 0.0f);
                const size_t end = std::min(cmds[c].instanceFirst + cmds[c].instanceCount, list.size());
                for (size_t i = cmds[c].instanceFirst; i < end; ++i) uniteInto(acc, haloBounds(list[i], halo));
            }
        }

        std::optional<AffineBounds> contentBounds(const DrawBuffers &buffers, const Group &g) {
            std::optional<AffineBounds> bounds;
            uniteInstances(bounds, buffers.boxes(), g.boxes);
            uniteInstances(bounds, buffers.texts(), g.texts);
            uniteInstances(bounds, buffers.images(), g.images);
            uniteShadowHalos(bounds, buffers.commands(), g.cmd + 1, DrawKind::TextShadow, buffers.texts());
            uniteShadowHalos(bounds, buffers.commands(), g.cmd + 1, DrawKind::ImageShadow, buffers.images());
            uniteBackdrops(bounds, buffers.commands(), g.cmd + 1);

            return bounds;
        }

        AffineBounds withEffectReach(AffineBounds bounds, const LayerEffect &effect) {
            if (effect.blur > 0.0f) bounds = grownBounds(bounds, 3.0f * effect.blur);

            return withShadow(bounds, effect.shadow);
        }
    }

    AffineBounds grownBounds(const AffineBounds &b, float by) {
        return AffineBounds{b.x0 - by, b.y0 - by, b.x1 + by, b.y1 + by};
    }

    std::optional<AffineBounds> groupBounds(const DrawBuffers &buffers, const Group &g, const LayerEffect *effect) {
        const std::optional<AffineBounds> bounds = contentBounds(buffers, g);
        if (!bounds || !effect) return bounds;

        return withEffectReach(*bounds, *effect);
    }
}
