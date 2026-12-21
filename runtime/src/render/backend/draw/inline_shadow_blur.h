#ifndef CREACT_RENDER_BACKEND_DRAW_INLINE_SHADOW_BLUR_H
#define CREACT_RENDER_BACKEND_DRAW_INLINE_SHADOW_BLUR_H

#include "render/backend/draw/draw_list.h"

#include <vector>

namespace creact {
    void textsWithInlineShadowBlur(const DrawList &list, std::vector<TextInstance> &out);
}

#endif
