#ifndef CREACT_RENDER_BACKEND_GL_BLEND_STATE_H
#define CREACT_RENDER_BACKEND_GL_BLEND_STATE_H

#include "render/style/blend_mode.h"

namespace creact {
    void setGlBlendMode(BlendMode mode);

    void enableGlBlend(BlendMode mode);
}

#endif
