#ifndef CREACT_SMOKE_SCALE_H
#define CREACT_SMOKE_SCALE_H

namespace creact::smoke {
    constexpr int kLogicalWidth = 1280;
    constexpr int kLogicalHeight = 720;

    constexpr float kMinScale = 0.25f;
    constexpr float kMaxScale = 4.00f;
    constexpr float kScaleStep = 0.25f;

    struct ContentExtent {
        int width = 0;
        int height = 0;
        float scale = 0.0f;
    };

    struct WindowGeometry {
        int width = 0;
        int height = 0;
        float scale = 0.0f;
        bool clamped = false;
    };

    inline float clampScaleToRange(float scale) {
        if (scale < kMinScale) return kMinScale;

        if (scale > kMaxScale) return kMaxScale;

        return scale;
    }

    inline int scaledWidth(float scale) {
        return int(float(kLogicalWidth) * scale + 0.5f);
    }
    inline int scaledHeight(float scale) {
        return int(float(kLogicalHeight) * scale + 0.5f);
    }

    inline float fitScaleForSize(int w, int h) {
        if (w <= 0 || h <= 0) return 0.0f;

        const float sx = float(w) / float(kLogicalWidth);
        const float sy = float(h) / float(kLogicalHeight);

        return sx < sy ? sx : sy;
    }

    inline ContentExtent contentExtentForPixels(int pw, int ph) {
        ContentExtent e;
        e.scale = fitScaleForSize(pw, ph);
        if (e.scale <= 0.0f) return e;

        e.width = scaledWidth(e.scale);
        e.height = scaledHeight(e.scale);
        if (e.width > pw) e.width = pw;

        if (e.height > ph) e.height = ph;

        return e;
    }

    inline WindowGeometry geometryForScale(float requested, int availW, int availH) {
        WindowGeometry g;
        g.scale = clampScaleToRange(requested);
        g.width = scaledWidth(g.scale);
        g.height = scaledHeight(g.scale);

        const bool haveW = availW > 0;
        const bool haveH = availH > 0;
        if (!haveW && !haveH) return g;

        const int limitW = haveW ? availW : g.width;
        const int limitH = haveH ? availH : g.height;
        if (g.width <= limitW && g.height <= limitH) return g;

        const float fit = fitScaleForSize(limitW, limitH);
        if (fit <= 0.0f) return g;

        g.scale = fit < g.scale ? fit : g.scale;
        g.width = scaledWidth(g.scale);
        g.height = scaledHeight(g.scale);
        g.clamped = true;

        return g;
    }

    inline float stepScale(float current, int dir) {
        if (dir == 0) return clampScaleToRange(current);

        const float notches = current / kScaleStep;
        float target;
        if (dir > 0) {
            target = (float(int(notches + 1e-4f)) + 1.0f) * kScaleStep;
        } else {
            float down = float(int(notches - 1e-4f)) * kScaleStep;
            if (down >= current - 1e-4f) down -= kScaleStep;

            target = down;
        }

        return clampScaleToRange(target);
    }
}

#endif
