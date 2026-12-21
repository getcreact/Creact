#ifndef CREACT_RENDER_BACKEND_GL_FRAMEBUFFER_BLIT_H
#define CREACT_RENDER_BACKEND_GL_FRAMEBUFFER_BLIT_H

#include "render/backend/gl/gl_api.h"
#include "render/backend/scissor_stack.h"

namespace creact {
    struct BlitSide {
        GLuint framebuffer;
        int height;
        ScissorRect rect;
    };

    void blitFramebuffer(const BlitSide &from, const BlitSide &to, GLenum filter);
}

#endif
