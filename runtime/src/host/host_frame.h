#ifndef CREACT_HOST_HOST_FRAME_H
#define CREACT_HOST_HOST_FRAME_H

#include "creact/creact.hpp"

#include "host/host_surface.h"
#include "host/last_error.h"
#include "layout/layout.h"
#include "render/backend/renderer.h"
#include "render/caret/caret_blink.h"
#include "render/gif/gif_animations.h"
#include "render/primitive_node.h"
#include "render/svg/svg_raster_cache.h"

#include <atomic>
#include <memory>
#include <string>

namespace creact {
    struct FrameActivity {
        bool layoutDirty = false;
        bool animActive = false;
        bool scrollActive = false;

        bool any() const { return layoutDirty || animActive || scrollActive; }
    };

    class HostFrame {
    public:
        HostFrame(const Host::CreateInfo &info, HostSurface &surface, LastError &errors);

        bool initRenderer(std::string *error);

        void resetRenderer() { renderer_.reset(); }

        Renderer *renderer() const { return renderer_.get(); }

        MeasureGlyphSource *measureGlyphs() const { return renderer_ ? renderer_->measureGlyphs() : nullptr; }

        void resizeRenderer(int w, int h, float scale);

        void followSystemFonts();

        void invalidateTexture(const std::string &asset);

        void requestRedraw() { needsRedraw_.store(true, std::memory_order_relaxed); }

        bool needsRedraw() const { return needsRedraw_.load(std::memory_order_relaxed); }

        bool animActive() const { return animActive_; }

        bool scrollActive() const { return scrollActive_; }

        void noteFirstCommit(bool committed);

        FrameActivity advance(Layout &layout, PrimitiveNode *root, float dt);

        void advanceGifs(GifAnimations &gifs);

        void advanceCaret(CaretBlink &caret);

        void prepare(PrimitiveNode *root, SvgRasterCache &svgRasters);

        void renderFrame(PrimitiveNode *root, bool open, int swW, int swH);

        void renderInto(PrimitiveNode *root, bool open, void *commandBuffer, void *colorTarget, int swW, int swH);

        void surfaceLost();

        bool restoreSurface(Layout &layout);

        void reportHeadlessShutdown();

    private:
        void present(PrimitiveNode *root, bool open, void *commandBuffer, void *colorTarget, int swW, int swH,
                     bool intoTarget);

        void reportFrameDropped(void *commandBuffer, void *colorTarget);

        void noteFirstFrame();

        const Host::CreateInfo &info_;
        HostSurface &surface_;
        LastError &errors_;
        std::unique_ptr<Renderer> renderer_;
        std::atomic<bool> needsRedraw_{true};
        bool animActive_ = false;
        bool scrollActive_ = false;
        bool surfaceLost_ = false;
        bool loggedEntryPointMismatch_ = false;
        bool loggedZeroSize_ = false;
        bool sawFirstCommit_ = false;
        bool sawFirstLayout_ = false;
        bool sawFirstFrame_ = false;
    };
}

#endif
