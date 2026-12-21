#ifndef CREACT_RENDER_BACKEND_DRAW_SHADOW_BLUR_H
#define CREACT_RENDER_BACKEND_DRAW_SHADOW_BLUR_H

#include <algorithm>

namespace creact {
    constexpr float kMaxBoxShadowBlur = 200.0f;
    constexpr float kMaxShadowBlur = 64.0f;
    constexpr float kSharpShadowBlur = 0.5f;

    inline float clampShadowBlur(float blur, float maxBlur) {
        return std::clamp(blur, 0.0f, maxBlur);
    }

    inline bool blursOffscreen(float blur) {
        return blur > kSharpShadowBlur;
    }
}

#endif
