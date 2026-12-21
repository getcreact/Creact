#ifndef CREACT_RENDER_BACKEND_DRAW_DRAW_TYPES_H
#define CREACT_RENDER_BACKEND_DRAW_DRAW_TYPES_H

#include "render/style/blend_mode.h"
#include "render/style/gradient/gradient_spec.h"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace creact {
    enum class DrawKind : uint8_t {
        Box,
        Text,
        TextShadow,
        Image,
        ImageShadow,
        BeginClip,
        EndClip,
        BeginLayer,
        EndLayer,
        Backdrop,
    };

    struct WaveLine {
        float amplitude = 0.0f;
        float wavelength = 0.0f;
        float thickness = 0.0f;
    };

    struct ClipRect {
        float x = 0, y = 0, w = 0, h = 0;
    };

    struct ClipShape {
        float toLocal[6] = {1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f};
        float halfW = 0.0f, halfH = 0.0f;
        float radii[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    };

    constexpr int kMaxShapedClips = 2;

    struct ClipUniforms {
        float info[4] = {0.0f, 0.0f, 0.0f, 0.0f};
        float matrix[kMaxShapedClips][4] = {};
        float offset[kMaxShapedClips][4] = {};
        float radii[kMaxShapedClips][4] = {};
    };

    static_assert(sizeof(ClipUniforms) == 16 * (1 + 3 * kMaxShapedClips));

    struct GradientUniforms {
        float info[4] = {0.0f, 0.0f, 0.0f, 0.0f};
        float colors[kMaxGradientStops][4] = {};
        float offsets[kMaxGradientStops / 4][4] = {};
    };

    static_assert(kMaxGradientStops % 4 == 0);
    static_assert(sizeof(GradientUniforms) == 16 * (1 + kMaxGradientStops + kMaxGradientStops / 4));

    constexpr int kMaxMaskPoints = 32;

    enum class MaskKind : uint8_t {
        None = 0,
        RoundedRect = 1,
        Ellipse = 2,
        PolygonNonZero = 3,
        PolygonEvenOdd = 4,
    };

    struct EffectMask {
        MaskKind kind = MaskKind::None;
        float toLocal[6] = {1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f};
        float half[2] = {0.0f, 0.0f};
        float radii[4] = {0.0f, 0.0f, 0.0f, 0.0f};
        int pointCount = 0;
        float points[kMaxMaskPoints][2] = {};
    };

    enum class DropShadowPaint : uint8_t {
        PerShape,
        FromLayer,
    };

    struct LayerShadow {
        bool present = false;
        float dx = 0.0f;
        float dy = 0.0f;
        float sigma = 0.0f;
        float color[4] = {0.0f, 0.0f, 0.0f, 0.0f};
        bool filtered = false;
    };

    struct LayerEffect {
        float opacity = 1.0f;
        BlendMode blend = BlendMode::Normal;
        float blur = 0.0f;
        bool colorMatrix = false;
        float matrix[20] = {1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 1, 0};
        EffectMask mask;
        LayerShadow shadow;
        bool fromParent = false;
        bool overLayer = false;

        bool fixedBlend() const { return fixedFunctionBlendOver(blend, overLayer); }

        bool readsBackdrop() const { return blend != BlendMode::Normal && !fixedBlend(); }
    };

    struct LayerRect {
        int x = 0, y = 0, w = 0, h = 0;
        int targetW = 0, targetH = 0;

        bool empty() const { return w <= 0 || h <= 0 || targetW <= 0 || targetH <= 0; }
    };

    struct DrawCmd {
        DrawKind kind = DrawKind::Box;
        size_t instanceFirst = 0;
        size_t instanceCount = 0;
        void *texture = nullptr;
        float shadowBlur = 0.0f;
        BlendMode blend = BlendMode::Normal;
        ClipRect clip;
        int shape = -1;
        int effect = -1;
        int gradient = -1;
        int layer = -1;
    };

    template<class T>
    const T *entryAt(const std::vector<T> &entries, int index) {
        return index >= 0 && size_t(index) < entries.size() ? &entries[size_t(index)] : nullptr;
    }
}

#endif
