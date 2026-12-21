#include "window_scaling.h"

#include "log.h"
#include "scale.h"

#include <cstdio>

namespace creact::smoke {
    namespace {
        void usableDisplayBounds(SDL_Window *window, int &outW, int &outH) {
            outW = 0;
            outH = 0;
            SDL_DisplayID display = window ? SDL_GetDisplayForWindow(window) : 0;
            if (display == 0) display = SDL_GetPrimaryDisplay();

            if (display == 0) return;

            SDL_Rect bounds{};
            if (!SDL_GetDisplayUsableBounds(display, &bounds)) return;

            if (bounds.w <= 0 || bounds.h <= 0) return;

            int top = 0, left = 0, bottom = 0, right = 0;
            if (window && SDL_GetWindowBordersSize(window, &top, &left, &bottom, &right)) {
                bounds.w -= (left + right);
                bounds.h -= (top + bottom);
            }

            outW = bounds.w > 0 ? bounds.w : 0;
            outH = bounds.h > 0 ? bounds.h : 0;
        }

        void updateWindowTitle(SDL_Window *window, const char *backendName, float scale, int windowW, int windowH) {
            if (!window) return;

            char title[192];
            std::snprintf(title, sizeof(title), "creact smoke (%s, %.2fx, logical %dx%d, window %dx%d)",
                          backendName ? backendName : "?", scale, kLogicalWidth, kLogicalHeight, windowW, windowH);
            SDL_SetWindowTitle(window, title);
        }
    }

    float windowPixelDensity(SDL_Window *window) {
        if (!window) return 1.0f;

        int uw = 0, uh = 0, pw = 0, ph = 0;
        if (!SDL_GetWindowSize(window, &uw, &uh) || uw <= 0) return 1.0f;

        if (!SDL_GetWindowSizeInPixels(window, &pw, &ph) || pw <= 0) return 1.0f;

        return float(pw) / float(uw);
    }

    float applyViewport(Host &host, BackendContext &ctx, const SmokeBackend &backend, const char *reason) {
        int windowW = ctx.width, windowH = ctx.height;
        SDL_GetWindowSize(ctx.window, &windowW, &windowH);
        if (windowW > 0) ctx.width = windowW;

        if (windowH > 0) ctx.height = windowH;

        int pixelW = ctx.width, pixelH = ctx.height;
        SDL_GetWindowSizeInPixels(ctx.window, &pixelW, &pixelH);

        const float density = windowPixelDensity(ctx.window);
        const ContentExtent extent = contentExtentForPixels(pixelW, pixelH);
        const float deviceScale = extent.scale > 0.0f ? extent.scale : density;
        const float effective = density > 0.0f ? deviceScale / density : deviceScale;

        host.resize(kLogicalWidth, kLogicalHeight, deviceScale);
        updateWindowTitle(ctx.window, backend.name, effective, ctx.width, ctx.height);

        const ViewportReading reading{pixelW, pixelH, effective};
        if (ctx.loggedViewport != reading) {
            ctx.loggedViewport = reading;
            logf("[smoke] scale %s: %.3fx logical=%dx%d window=%dx%d pixels=%dx%d "
                 "content=%dx%d letterbox=%dx%d density=%.2f deviceScale=%.3f\n",
                 reason, effective, kLogicalWidth, kLogicalHeight, ctx.width, ctx.height, pixelW, pixelH, extent.width,
                 extent.height, pixelW - extent.width, pixelH - extent.height, density, deviceScale);
        }

        return effective;
    }

    float applyScale(Host &host, BackendContext &ctx, const SmokeBackend &backend, float requested,
                     const char *reason) {
        int availW = 0, availH = 0;
        usableDisplayBounds(ctx.window, availW, availH);
        const WindowGeometry geo = geometryForScale(requested, availW, availH);
        if (geo.clamped) {
            logf("[smoke] scale %s: requested %.3fx would need %dx%d, clamped to %.3fx "
                 "(%dx%d) to fit usable display area %dx%d\n",
                 reason, clampScaleToRange(requested), scaledWidth(clampScaleToRange(requested)),
                 scaledHeight(clampScaleToRange(requested)), geo.scale, geo.width, geo.height, availW, availH);
        }

        if (ctx.window) SDL_SetWindowSize(ctx.window, geo.width, geo.height);

        ctx.width = geo.width;
        ctx.height = geo.height;

        return applyViewport(host, ctx, backend, reason);
    }

    void snapWindowToAspect(BackendContext &ctx) {
        if (!ctx.window) return;

        int w = 0, h = 0;
        if (!SDL_GetWindowSize(ctx.window, &w, &h) || w <= 0 || h <= 0) return;

        const float fit = fitScaleForSize(w, h);
        const int snappedW = scaledWidth(fit);
        const int snappedH = scaledHeight(fit);
        if (snappedW < 1 || snappedH < 1) return;

        if (w - snappedW <= 2 && h - snappedH <= 2) return;

        SDL_SetWindowSize(ctx.window, snappedW, snappedH);
        ctx.width = snappedW;
        ctx.height = snappedH;
    }

    WindowGeometry startupGeometry(float requestedScale) {
        int availW = 0, availH = 0;
        usableDisplayBounds(nullptr, availW, availH);
        const WindowGeometry startup = geometryForScale(requestedScale, availW, availH);
        if (startup.clamped) {
            logf("[smoke] scale startup: requested %.3fx clamped to %.3fx to fit usable display area %dx%d\n",
                 requestedScale, startup.scale, availW, availH);
        }

        return startup;
    }
}
