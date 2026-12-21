#ifndef CREACT_RENDER_STYLE_CLIP_PATH_GEOMETRY_H
#define CREACT_RENDER_STYLE_CLIP_PATH_GEOMETRY_H

#include "render/style/clip_path.h"
#include "render/style/length_percentage.h"

#include <cstddef>
#include <span>

namespace creact {
    struct ResolvedClipPath {
        ClipPathKind kind = ClipPathKind::None;
        float x = 0, y = 0, w = 0, h = 0;
        float radii[4] = {0, 0, 0, 0};
        float cx = 0, cy = 0, rx = 0, ry = 0;
        bool evenOdd = false;
        std::span<const LengthPercentage> polygon;
        float boxW = 0, boxH = 0;

        size_t pointCount() const { return polygon.size() / 2; }

        float pointX(size_t i) const { return polygon[i * 2].resolve(boxW); }

        float pointY(size_t i) const { return polygon[i * 2 + 1].resolve(boxH); }
    };

    ResolvedClipPath resolveClipPath(const ClipPathSpec &spec, float w, float h);

    bool clipPathContains(const ResolvedClipPath &clip, float x, float y);
}

#endif
