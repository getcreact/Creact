#include "host/host_frame.h"

#include "core/math.h"
#include "diagnostics/bench_probes.h"
#include "diagnostics/boot_timing.h"
#include "diagnostics/log.h"
#include "host/platform_conventions.h"
#include "render/style/animator.h"

#include <utility>

namespace creact {
    namespace {
        void resolveStyles(Layout &layout, PrimitiveNode *root) {
            CREACT_BENCH_STAGE(Style);
            layout.resolveInheritance(root);
        }
    }

    HostFrame::HostFrame(const Host::CreateInfo &info, HostSurface &surface, LastError &errors)
        : info_(info), surface_(surface), errors_(errors) {
    }

    bool HostFrame::initRenderer(std::string *error) {
        if (!info_.nativeDevice && info_.backend != CREACT_RENDER_BACKEND_OPENGL &&
            info_.backend != CREACT_RENDER_BACKEND_EXTERNAL) {
            CREACT_LOG_INFO("Host: no GPU device, running headless (renderer disabled)");

            return true;
        }

        Renderer::Options renderOpts;
        renderOpts.nativeWindow = info_.nativeWindow;
        renderOpts.nativeDevice = info_.nativeDevice;
        renderOpts.nativeQueue = info_.nativeQueue;
        renderOpts.nativeDeviceFlags = info_.nativeDeviceFlags;
        renderOpts.assetsRoot = info_.assetsRoot;
        renderOpts.assetSource = info_.assetSource;
        renderOpts.resolveTexture = info_.resolveNativeTexture;
        renderOpts.resolveGLTexture = info_.resolveGLTexture;
        renderOpts.systemFonts = systemFontFamiliesOf(info_.conventions);
        renderOpts.backend = Renderer::Backend::SDL3GPU;
        if (info_.backend == CREACT_RENDER_BACKEND_OPENGL) {
            renderOpts.backend = Renderer::Backend::OpenGL;
        } else if (info_.backend == CREACT_RENDER_BACKEND_EXTERNAL) {
            renderOpts.backend = Renderer::Backend::External;
        }

        renderer_ = std::make_unique<Renderer>(std::move(renderOpts));
        {
            CREACT_BOOT_PHASE("gpu.renderer_init");
            if (!renderer_->init(error)) return false;
        }
        renderer_->resize(info_.logicalWidth, info_.logicalHeight, info_.deviceScale);

        return true;
    }

    void HostFrame::resizeRenderer(int w, int h, float scale) {
        if (renderer_) renderer_->resize(w, h, scale);
    }

    void HostFrame::followSystemFonts() {
        if (renderer_) renderer_->setSystemFontFamilies(systemFontFamiliesOf(info_.conventions));
    }

    void HostFrame::invalidateTexture(const std::string &asset) {
        if (renderer_) renderer_->invalidateTexture(asset);

        needsRedraw_.store(true, std::memory_order_relaxed);
    }

    void HostFrame::noteFirstCommit(bool committed) {
        if (sawFirstCommit_ || !committed) return;

        sawFirstCommit_ = true;
        creact::diag::markMilestone("boot.first_commit");
    }

    FrameActivity HostFrame::advance(Layout &layout, PrimitiveNode *root, float dt) {
        FrameActivity activity;
        const double nowMs = creact::nowMs();
        {
            CREACT_BENCH_STAGE(Animate);
            activity.animActive = layout.tickAnimations(nowMs);
            activity.scrollActive = layout.tickScrollMomentum(dt);
        }
        activity.layoutDirty = layout.takeDirty();
        const bool inheritanceDirty = layout.takeInheritanceDirty();
        if (!activity.layoutDirty && inheritanceDirty) resolveStyles(layout, root);

        if (activity.layoutDirty) {
            CREACT_BOOT_PHASE("layout.calculate");
            resolveStyles(layout, root);
            {
                CREACT_BENCH_STAGE(Layout);
                layout.calculateIfStale(root, static_cast<float>(info_.logicalWidth),
                                        static_cast<float>(info_.logicalHeight));
            }
            if (!sawFirstLayout_) {
                sawFirstLayout_ = true;
                creact::diag::markMilestone("boot.first_layout");
            }
        }

        animActive_ = activity.animActive;
        scrollActive_ = activity.scrollActive;
        if (activity.any()) needsRedraw_.store(true, std::memory_order_relaxed);

        return activity;
    }

    void HostFrame::advanceGifs(GifAnimations &gifs) {
        const auto invalidate = [this](const std::string &asset) {
            if (renderer_) renderer_->invalidateTexture(asset);
        };
        if (gifs.update(creact::nowMs(), info_.assetSource, invalidate)) requestRedraw();
    }

    void HostFrame::advanceCaret(CaretBlink &caret) {
        if (caret.update(creact::nowMs())) requestRedraw();
    }

    void HostFrame::prepare(PrimitiveNode *root, SvgRasterCache &svgRasters) {
        if (!renderer_ || !needsRedraw_.load(std::memory_order_relaxed)) return;

        const float ds = positiveOrOne(info_.deviceScale);
        const int fbW = requestedOrScaled(surface_.swapchainW, info_.logicalWidth, ds);
        const int fbH = requestedOrScaled(surface_.swapchainH, info_.logicalHeight, ds);
        const float sx = info_.logicalWidth > 0 ? float(fbW) / float(info_.logicalWidth) : ds;
        const float sy = info_.logicalHeight > 0 ? float(fbH) / float(info_.logicalHeight) : ds;
        svgRasters.update(sx, sy, [this](const std::string &asset) { renderer_->invalidateTexture(asset); });
        renderer_->prepare(root, fbW, fbH);
    }

    void HostFrame::renderFrame(PrimitiveNode *root, bool open, int swW, int swH) {
        present(root, open, nullptr, nullptr, swW, swH, false);
    }

    void HostFrame::renderInto(PrimitiveNode *root, bool open, void *commandBuffer, void *colorTarget, int swW,
                               int swH) {
        present(root, open, commandBuffer, colorTarget, swW, swH, true);
    }

    void HostFrame::present(PrimitiveNode *root, bool open, void *commandBuffer, void *colorTarget, int swW, int swH,
                            bool intoTarget) {
        if (!open || !renderer_) return;

        if (swW > 0) surface_.swapchainW = swW;

        if (swH > 0) surface_.swapchainH = swH;

        needsRedraw_.store(false, std::memory_order_relaxed);
        bool drew = false;
        {
            CREACT_BOOT_PHASE("render.first_frame");
            drew = intoTarget ? renderer_->renderInto(root, commandBuffer, colorTarget, swW, swH)
                              : renderer_->renderFrame(root, swW, swH);
        }
        if (!drew) {
            needsRedraw_.store(true, std::memory_order_relaxed);
            reportFrameDropped(commandBuffer, colorTarget);

            return;
        }

        noteFirstFrame();
        if (renderer_->wantsAnotherFrame()) needsRedraw_.store(true, std::memory_order_relaxed);
    }

    void HostFrame::reportFrameDropped(void *commandBuffer, void *colorTarget) {
        if (info_.logicalWidth <= 0 || info_.logicalHeight <= 0) {
            if (loggedZeroSize_) return;

            loggedZeroSize_ = true;
            errors_.record("creact: the render surface is " + std::to_string(info_.logicalWidth) + " x " +
                           std::to_string(info_.logicalHeight) +
                           ", so nothing can be drawn. Call resize(width, height, deviceScale) "
                           "(creact_host_resize) with the real surface size before the first frame, or set "
                           "logical_width / logical_height in creact_host_create_info.");

            return;
        }

        const char *mismatch = renderer_->entryPointMismatch(commandBuffer, colorTarget);
        if (!mismatch) return;

        if (loggedEntryPointMismatch_) return;

        loggedEntryPointMismatch_ = true;
        errors_.record(mismatch);
    }

    void HostFrame::noteFirstFrame() {
        if (sawFirstFrame_) return;

        sawFirstFrame_ = true;
        creact::diag::markMilestone("boot.first_frame");
        creact::diag::reportPhases("host");
    }

    void HostFrame::surfaceLost() {
        if (surfaceLost_) return;

        surfaceLost_ = true;
        if (renderer_) renderer_->surfaceLost();
    }

    bool HostFrame::restoreSurface(Layout &layout) {
        if (!surfaceLost_) return true;

        std::string err;
        if (renderer_ && !renderer_->surfaceRestored(info_.nativeWindow, &err)) {
            errors_.record("creact::Host surface restore failed: " + err);

            return false;
        }

        surfaceLost_ = false;
        if (renderer_) {
            renderer_->resize(info_.logicalWidth, info_.logicalHeight, info_.deviceScale);
        }

        layout.markDirty();

        return true;
    }

    void HostFrame::reportHeadlessShutdown() {
        if (sawFirstFrame_) return;

        sawFirstFrame_ = true;
        creact::diag::reportPhases("host (headless)");
    }
}
