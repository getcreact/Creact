#ifndef CREACT_RENDER_BACKEND_DRAW_LAYER_GROUPS_H
#define CREACT_RENDER_BACKEND_DRAW_LAYER_GROUPS_H

#include "render/affine.h"
#include "render/backend/draw/draw_target.h"
#include "render/backend/draw/draw_types.h"

#include <cstddef>
#include <limits>
#include <optional>

namespace creact {
    class LayerGroups {
    public:
        static constexpr size_t kMaxNestedLayers = 8;
        static constexpr size_t kNoEscape = std::numeric_limits<size_t>::max();

        struct Group {
            size_t cmd = 0;
            size_t boxes = 0;
            size_t texts = 0;
            size_t images = 0;
            size_t enclosingEscape = kNoEscape;
            bool layered = false;
            bool effect = false;
        };

        void beginFrame();

        size_t count() const { return count_; }

        size_t firstCommand() const { return firstCommand_; }

        bool overLayer() const { return open_ > 0; }

        bool depthLeft() const;

        Group begin(DrawBuffers &buffers);

        void end(DrawTarget target, const Group &group, float opacity, const LayerEffect *effect = nullptr);

        void noteClipEscape(size_t frameClipDepth, size_t clipDepth);

        void reserveRootLayer(DrawTarget target);

        void wrapInRootLayer(DrawTarget target);

    private:
        bool close(DrawTarget target, const Group &group, const std::optional<AffineBounds> &bounds, float opacity,
                   const LayerEffect *effect);

        size_t count_ = 0;
        size_t open_ = 0;
        size_t escapedClipDepth_ = kNoEscape;
        size_t firstCommand_ = 0;
        bool rootReserved_ = false;
    };

    std::optional<ClipRect> pixelRect(DrawTarget target, const AffineBounds &bounds);
}

#endif
