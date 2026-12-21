#ifndef CREACT_HOST_NODE_TRACKERS_H
#define CREACT_HOST_NODE_TRACKERS_H

#include "layout/image_loads.h"
#include "render/caret/caret_blink.h"
#include "render/gif/gif_animations.h"
#include "render/primitive_node.h"
#include "render/svg/svg_raster_cache.h"

namespace creact {
    class NodeTrackers {
    public:
        void track(PrimitiveNode *node);

        void forget(PrimitiveNode *node);

        SvgRasterCache &svgRasters() { return svgRasters_; }

        GifAnimations &gifs() { return gifs_; }

        const GifAnimations &gifs() const { return gifs_; }

        ImageLoads &imageLoads() { return imageLoads_; }

        CaretBlink &caretBlink() { return caretBlink_; }

        const CaretBlink &caretBlink() const { return caretBlink_; }

    private:
        SvgRasterCache svgRasters_;
        GifAnimations gifs_;
        ImageLoads imageLoads_;
        CaretBlink caretBlink_;
    };
}

#endif
